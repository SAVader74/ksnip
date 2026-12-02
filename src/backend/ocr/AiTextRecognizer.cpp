/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "AiTextRecognizer.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <QMutexLocker>
#include <QVector>
#include <QStringList>
#include <QTextStream>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

#include <onnxruntime_cxx_api.h>

namespace {

struct TextBox
{
	QRect rect;
	float score = 0;
	QString text;
};

struct Engine
{
	Ort::Env env{ORT_LOGGING_LEVEL_ERROR, "ksnip"};
	std::unique_ptr<Ort::Session> det;
	std::unique_ptr<Ort::Session> rec;
	QStringList keys;
	QString error;
	bool ready = false;
};

QMutex engineMutex;

QString modelFolder()
{
	return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("models"));
}

Engine &engine()
{
	static Engine instance;
	static bool tried = false;
	if (tried) {
		return instance;
	}
	tried = true;

	try {
		auto folder = QDir(modelFolder());
		auto detPath = folder.filePath(QStringLiteral("det.onnx"));
		auto recPath = folder.filePath(QStringLiteral("rec.onnx"));
		auto keysPath = folder.filePath(QStringLiteral("keys.txt"));
		if (!QFile::exists(detPath) || !QFile::exists(recPath) || !QFile::exists(keysPath)) {
			instance.error = QStringLiteral("AI model files not found in ") + folder.absolutePath();
			return instance;
		}

		QFile keysFile(keysPath);
		if (!keysFile.open(QIODevice::ReadOnly)) {
			instance.error = QStringLiteral("Could not read the AI dictionary.");
			return instance;
		}
		instance.keys = QString::fromUtf8(keysFile.readAll()).split(QLatin1Char(10));

		Ort::SessionOptions options;
		options.SetIntraOpNumThreads(4);
		options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
		instance.det = std::make_unique<Ort::Session>(instance.env, detPath.toStdWString().c_str(), options);
		instance.rec = std::make_unique<Ort::Session>(instance.env, recPath.toStdWString().c_str(), options);
		instance.ready = true;
	} catch (const std::exception &e) {
		instance.error = QString::fromUtf8(e.what());
	}
	return instance;
}

// Channels in BGR order, the way the models were trained
void fillBgr(const QImage &image, float *out, float mean[3], float scale[3])
{
	auto plane = static_cast<size_t>(image.width()) * image.height();
	for (int y = 0; y < image.height(); ++y) {
		auto line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
		for (int x = 0; x < image.width(); ++x) {
			auto index = static_cast<size_t>(y) * image.width() + x;
			out[index] = (qBlue(line[x]) * scale[0]) - mean[0];
			out[plane + index] = (qGreen(line[x]) * scale[1]) - mean[1];
			out[2 * plane + index] = (qRed(line[x]) * scale[2]) - mean[2];
		}
	}
}

QVector<TextBox> detect(Engine &e, const QImage &source)
{
	QVector<TextBox> boxes;

	// Small screenshots are enlarged, huge ones reduced, text should be roughly 20 to 40 pixels tall for the model
	double longSide = qMax(source.width(), source.height());
	double factor = 1.0;
	if (longSide < 1200) { factor = qMin(2.0, 1600.0 / longSide); }
	else if (longSide > 2400) { factor = 2400.0 / longSide; }

	int w = qMax(32, (static_cast<int>(source.width() * factor) + 16) / 32 * 32);
	int h = qMax(32, (static_cast<int>(source.height() * factor) + 16) / 32 * 32);
	auto resized = source.scaled(w, h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGB32);

	std::vector<float> input(static_cast<size_t>(3) * w * h);
	float mean[3] = {0.485f / 0.229f, 0.456f / 0.224f, 0.406f / 0.225f};
	float scale[3] = {1.0f / 255.0f / 0.229f, 1.0f / 255.0f / 0.224f, 1.0f / 255.0f / 0.225f};
	fillBgr(resized, input.data(), mean, scale);

	auto memory = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
	std::array<int64_t, 4> shape{1, 3, h, w};
	auto tensor = Ort::Value::CreateTensor<float>(memory, input.data(), input.size(), shape.data(), shape.size());

	Ort::AllocatorWithDefaultOptions allocator;
	auto inputName = e.det->GetInputNameAllocated(0, allocator);
	auto outputName = e.det->GetOutputNameAllocated(0, allocator);
	const char *inputNames[] = {inputName.get()};
	const char *outputNames[] = {outputName.get()};
	auto output = e.det->Run(Ort::RunOptions{nullptr}, inputNames, &tensor, 1, outputNames, 1);
	const float *prob = output[0].GetTensorData<float>();

	// Find the connected blobs of "this is text" pixels
	std::vector<unsigned char> seen(static_cast<size_t>(w) * h, 0);
	std::vector<int> stack;
	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			auto start = static_cast<size_t>(y) * w + x;
			if (seen[start] || prob[start] <= 0.3f) { continue; }

			int minX = x, maxX = x, minY = y, maxY = y;
			double sum = 0;
			int count = 0;
			stack.clear();
			stack.push_back(static_cast<int>(start));
			seen[start] = 1;
			while (!stack.empty()) {
				auto index = stack.back();
				stack.pop_back();
				int px = index % w, py = index / w;
				sum += prob[index];
				++count;
				minX = qMin(minX, px); maxX = qMax(maxX, px);
				minY = qMin(minY, py); maxY = qMax(maxY, py);
				const int dx[4] = {1, -1, 0, 0};
				const int dy[4] = {0, 0, 1, -1};
				for (int k = 0; k < 4; ++k) {
					int nx = px + dx[k], ny = py + dy[k];
					if (nx < 0 || ny < 0 || nx >= w || ny >= h) { continue; }
					auto n = static_cast<size_t>(ny) * w + nx;
					if (!seen[n] && prob[n] > 0.3f) { seen[n] = 1; stack.push_back(static_cast<int>(n)); }
				}
			}

			double bw = maxX - minX + 1, bh = maxY - minY + 1;
			if (qMin(bw, bh) < 3 || count < 12) { continue; }
			double score = sum / count;
			if (score < 0.5) { continue; }

			// The model draws the text area a bit smaller than the text, grow it back
			double grow = bw * bh * 1.6 / (2.0 * (bw + bh));
			double sx = static_cast<double>(w) / source.width();
			double sy = static_cast<double>(h) / source.height();
			double left = (minX - grow) / sx;
			double right = (maxX + 1 + grow) / sx;
			double top = (minY - grow) / sy;
			double bottom = (maxY + 1 + grow) / sy;

			QRect rect(QPoint(qMax(0, static_cast<int>(std::floor(left))), qMax(0, static_cast<int>(std::floor(top)))),
					   QPoint(qMin(source.width() - 1, static_cast<int>(std::ceil(right))), qMin(source.height() - 1, static_cast<int>(std::ceil(bottom)))));
			if (rect.width() < 4 || rect.height() < 4) { continue; }

			TextBox box;
			box.rect = rect;
			box.score = static_cast<float>(score);
			boxes.append(box);
		}
	}
	return boxes;
}

QString readLine(Engine &e, const QImage &source, const QRect &rect)
{
	auto crop = source.copy(rect).convertToFormat(QImage::Format_RGB32);
	const int targetHeight = 48;
	int targetWidth = qBound(16, static_cast<int>(std::ceil(static_cast<double>(crop.width()) * targetHeight / crop.height())), 3200);
	auto line = crop.scaled(targetWidth, targetHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

	std::vector<float> input(static_cast<size_t>(3) * targetWidth * targetHeight);
	float mean[3] = {1.0f, 1.0f, 1.0f};
	float scale[3] = {2.0f / 255.0f, 2.0f / 255.0f, 2.0f / 255.0f};
	fillBgr(line, input.data(), mean, scale);

	auto memory = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
	std::array<int64_t, 4> shape{1, 3, targetHeight, targetWidth};
	auto tensor = Ort::Value::CreateTensor<float>(memory, input.data(), input.size(), shape.data(), shape.size());

	Ort::AllocatorWithDefaultOptions allocator;
	auto inputName = e.rec->GetInputNameAllocated(0, allocator);
	auto outputName = e.rec->GetOutputNameAllocated(0, allocator);
	const char *inputNames[] = {inputName.get()};
	const char *outputNames[] = {outputName.get()};
	auto output = e.rec->Run(Ort::RunOptions{nullptr}, inputNames, &tensor, 1, outputNames, 1);

	auto info = output[0].GetTensorTypeAndShapeInfo();
	auto dims = info.GetShape();
	if (dims.size() != 3) { return QString(); }
	auto steps = static_cast<int>(dims[1]);
	auto classes = static_cast<int>(dims[2]);
	const float *data = output[0].GetTensorData<float>();

	QString result;
	int last = 0;
	for (int t = 0; t < steps; ++t) {
		auto row = data + static_cast<size_t>(t) * classes;
		int best = static_cast<int>(std::max_element(row, row + classes) - row);
		if (best != 0 && best != last) {
			// Index 0 is "nothing", then the dictionary, then a space as the very last entry
			if (best - 1 < e.keys.size()) { result += e.keys.at(best - 1); }
			else if (best - 1 == e.keys.size()) { result += QLatin1Char(' '); }
		}
		last = best;
	}
	return result;
}

QString arrange(QVector<TextBox> boxes)
{
	std::sort(boxes.begin(), boxes.end(), [](const TextBox &a, const TextBox &b) { return a.rect.center().y() < b.rect.center().y(); });

	QVector<QVector<TextBox>> lines;
	for (auto const &box : boxes) {
		bool placed = false;
		if (!lines.isEmpty()) {
			auto &current = lines.last();
			int top = current.first().rect.top(), bottom = current.first().rect.bottom();
			for (auto const &other : current) { top = qMin(top, other.rect.top()); bottom = qMax(bottom, other.rect.bottom()); }
			int overlap = qMin(bottom, box.rect.bottom()) - qMax(top, box.rect.top());
			if (overlap > 0.5 * qMin(bottom - top, box.rect.height())) {
				current.append(box);
				placed = true;
			}
		}
		if (!placed) { lines.append({box}); }
	}

	QString result;
	int previousBottom = -1, previousHeight = 0;
	for (auto &line : lines) {
		std::sort(line.begin(), line.end(), [](const TextBox &a, const TextBox &b) { return a.rect.left() < b.rect.left(); });
		int top = line.first().rect.top(), bottom = line.first().rect.bottom();
		QStringList parts;
		for (auto const &box : line) {
			top = qMin(top, box.rect.top());
			bottom = qMax(bottom, box.rect.bottom());
			parts << box.text;
		}
		if (previousBottom >= 0) {
			result += QLatin1Char(10);
			if (top - previousBottom > 1.2 * qMax(previousHeight, bottom - top)) { result += QLatin1Char(10); }
		}
		result += parts.join(QLatin1Char(' '));
		previousBottom = bottom;
		previousHeight = bottom - top;
	}
	return result;
}

} // namespace

bool AiTextRecognizer::isAvailable()
{
	return QFile::exists(QDir(modelFolder()).filePath(QStringLiteral("rec.onnx")));
}

bool AiTextRecognizer::recognize(const QImage &image, QString &text, QString &error)
{
	QMutexLocker locker(&engineMutex);
	auto &e = engine();
	if (!e.ready) {
		error = e.error;
		return false;
	}

	try {
		auto source = image.convertToFormat(QImage::Format_RGB32);
		auto boxes = detect(e, source);

		// Tiny text loses its spaces and letters, enlarge the picture so the text is about 28 pixels tall and look again
		if (!boxes.isEmpty()) {
			QVector<int> heights;
			for (auto const &box : boxes) { heights.append(box.rect.height()); }
			std::sort(heights.begin(), heights.end());
			double median = heights.at(heights.size() / 2);
			if (median < 22 && qMax(source.width(), source.height()) < 2400) {
				double grow = qMin(3.0, 28.0 / qMax(1.0, median));
				source = source.scaled(static_cast<int>(source.width() * grow), static_cast<int>(source.height() * grow), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
				boxes = detect(e, source);
			}
		}
		QVector<TextBox> kept;
		for (auto &box : boxes) {
			box.text = readLine(e, source, box.rect).trimmed();
			if (!box.text.isEmpty()) { kept.append(box); }
		}
		text = arrange(kept);
		return true;
	} catch (const std::exception &ex) {
		error = QString::fromUtf8(ex.what());
		return false;
	}
}
