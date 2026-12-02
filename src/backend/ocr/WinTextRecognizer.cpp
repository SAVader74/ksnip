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

// WinRT headers first, they do not like to be included after Qt's macros
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Storage.Streams.h>

#include "WinTextRecognizer.h"
#ifdef KSNIP_AI_OCR
#include "AiTextRecognizer.h"
#endif

#include <limits>
#include <QRegularExpression>
#include <thread>
#include <vector>

using namespace winrt;
using namespace winrt::Windows::Graphics::Imaging;
using namespace winrt::Windows::Media::Ocr;
using namespace winrt::Windows::Storage::Streams;

WinTextRecognizer::WinTextRecognizer(const QImage &image, QObject *parent) :
	QThread(parent),
	mImage(image)
{
}

QImage WinTextRecognizer::prepare(const QImage &source, const OcrPreparation &options)
{
	auto image = source.convertToFormat(QImage::Format_ARGB32_Premultiplied);

	if (options.grayscale || options.autoInvert) {
		image = image.convertToFormat(QImage::Format_ARGB32);
		QVector<int> histogram(256, 0);
		for (int y = 0; y < image.height(); ++y) {
			auto line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
			for (int x = 0; x < image.width(); ++x) {
				histogram[qGray(line[x])]++;
			}
		}
		auto total = image.width() * image.height();
		int low = 0, high = 255, count = 0;
		for (int i = 0; i < 256; ++i) { count += histogram[i]; if (count > total / 100) { low = i; break; } }
		count = 0;
		for (int i = 255; i >= 0; --i) { count += histogram[i]; if (count > total / 100) { high = i; break; } }
		if (high - low < 20) { low = 0; high = 255; }

		qint64 sum = 0;
		for (int i = 0; i < 256; ++i) { sum += static_cast<qint64>(i) * histogram[i]; }
		auto invert = options.autoInvert && (sum / qMax(1, total)) < 128;

		for (int y = 0; y < image.height(); ++y) {
			auto line = reinterpret_cast<QRgb *>(image.scanLine(y));
			for (int x = 0; x < image.width(); ++x) {
				auto value = qBound(0, (qGray(line[x]) - low) * 255 / (high - low), 255);
				if (invert) { value = 255 - value; }
				line[x] = qRgb(value, value, value);
			}
		}
		image = image.convertToFormat(QImage::Format_ARGB32_Premultiplied);
	}

	auto scale = options.scale;
	if (scale <= 0) {
		scale = qMax(image.width(), image.height()) < 1200 ? 2.0 : 1.0;
	}
	if (scale != 1.0) {
		image = image.scaled(QSize(qRound(image.width() * scale), qRound(image.height() * scale)), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
	}

	if (options.sharpen) {
		QImage out = image.convertToFormat(QImage::Format_ARGB32);
		auto in = image.convertToFormat(QImage::Format_ARGB32);
		for (int y = 1; y < in.height() - 1; ++y) {
			auto up = reinterpret_cast<const QRgb *>(in.constScanLine(y - 1));
			auto mid = reinterpret_cast<const QRgb *>(in.constScanLine(y));
			auto down = reinterpret_cast<const QRgb *>(in.constScanLine(y + 1));
			auto dst = reinterpret_cast<QRgb *>(out.scanLine(y));
			for (int x = 1; x < in.width() - 1; ++x) {
				auto channel = [&](int shift) {
					int v = 5 * int((mid[x] >> shift) & 0xff) - int((up[x] >> shift) & 0xff) - int((down[x] >> shift) & 0xff) - int((mid[x - 1] >> shift) & 0xff) - int((mid[x + 1] >> shift) & 0xff);
					return qBound(0, v, 255);
				};
				dst[x] = qRgb(channel(16), channel(8), channel(0));
			}
		}
		image = out.convertToFormat(QImage::Format_ARGB32_Premultiplied);
	}

	auto maxSize = static_cast<int>(OcrEngine::MaxImageDimension());
	if (qMax(image.width(), image.height()) > maxSize) {
		image = image.scaled(maxSize, maxSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
	}

	return image;
}

QString WinTextRecognizer::recognizeBlocking(const QImage &source, const OcrPreparation &options, QString &language, QString &error)
{
	QString text;
	try {
		init_apartment(apartment_type::multi_threaded);

		auto engine = OcrEngine::TryCreateFromUserProfileLanguages();
		if (!engine) {
			error = tr("Windows has no text recognition language installed. In Windows Settings go to Time & language, "
					   "Language & region, add a language and tick \"Optical character recognition\".");
			return text;
		}
		language = QString::fromStdWString(engine.RecognizerLanguage().DisplayName().c_str());

		auto image = prepare(source, options);

		DataWriter writer;
		writer.WriteBytes(array_view<uint8_t const>(image.constBits(), image.constBits() + image.sizeInBytes()));
		auto buffer = writer.DetachBuffer();
		auto bitmap = SoftwareBitmap::CreateCopyFromBuffer(buffer, BitmapPixelFormat::Bgra8, image.width(), image.height(), BitmapAlphaMode::Premultiplied);

		auto result = engine.RecognizeAsync(bitmap).get();
		QStringList lines;
		for (auto const &line : result.Lines()) {
			lines << QString::fromStdWString(line.Text().c_str());
		}
		text = lines.join(QLatin1Char(10));
	} catch (hresult_error const &e) {
		error = tr("Text recognition failed: %1").arg(QString::fromStdWString(e.message().c_str()));
	} catch (...) {
		error = tr("Text recognition failed.");
	}
	return text;
}

static int editDistance(const QString &a, const QString &b)
{
	QVector<int> prev(b.size() + 1), cur(b.size() + 1);
	for (int j = 0; j <= b.size(); ++j) { prev[j] = j; }
	for (int i = 1; i <= a.size(); ++i) {
		cur[0] = i;
		for (int j = 1; j <= b.size(); ++j) {
			cur[j] = qMin(qMin(prev[j] + 1, cur[j - 1] + 1), prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1));
		}
		std::swap(prev, cur);
	}
	return prev[b.size()];
}

// Higher is better: rewards tokens that look like real words or numbers and punishes the junk the engine
// produces when it is struggling (stray symbols, letters of random case inside a word)
static int textQuality(const QString &text)
{
	static const QRegularExpression onlyLetters(QStringLiteral("^[A-Za-z]+$"));
	static const QRegularExpression oddCase(QStringLiteral("[a-z][A-Z]"));
	int score = 0;
	for (auto const &token : text.split(QRegularExpression(QStringLiteral("\s+")), Qt::SkipEmptyParts)) {
		int alnum = 0;
		for (auto ch : token) {
			if (ch.isLetterOrNumber()) { ++alnum; }
		}
		auto isGood = alnum * 10 >= token.size() * 6;
		// Letters of random case inside one word ("hclcIE") are a typical sign of misreading
		if (isGood && token.size() >= 4 && onlyLetters.match(token).hasMatch() && oddCase.match(token).hasMatch()) {
			isGood = false;
		}
		score += isGood ? alnum : -static_cast<int>(token.size());
	}
	return score;
}

QString WinTextRecognizer::recognizeBest(const QImage &image, QString &language, QString &error)
{
	// Different enlargements and a clean grayscale version help in different situations
	QList<OcrPreparation> variants;
	for (auto scale : { 1.0, 2.0, 3.0, 4.0 }) {
		OcrPreparation plain;
		plain.scale = scale;
		variants << plain;
	}
	for (auto scale : { 2.0, 3.0 }) {
		OcrPreparation clean;
		clean.scale = scale;
		clean.grayscale = true;
		clean.autoInvert = true;
		variants << clean;
	}

	QVector<QString> texts(variants.size());
	QVector<QString> errors(variants.size());
	QVector<QString> languages(variants.size());
	std::vector<std::thread> threads;
	for (int i = 0; i < variants.size(); ++i) {
		threads.emplace_back([&, i]() {
			texts[i] = recognizeBlocking(image, variants[i], languages[i], errors[i]);
		});
	}
	for (auto &thread : threads) {
		thread.join();
	}

	language = languages.value(0);
	if (!errors.value(0).isEmpty()) {
		error = errors.value(0);
		return {};
	}

	int best = 0;
	int bestScore = std::numeric_limits<int>::min();
	for (int i = 0; i < texts.size(); ++i) {
		auto score = textQuality(texts[i]);
		if (score > bestScore) {
			bestScore = score;
			best = i;
		}
	}
	return texts[best];
}

void WinTextRecognizer::run()
{
	QString language;
	QString error;
	QString text;
	QString aiError;
#ifdef KSNIP_AI_OCR
	if (AiTextRecognizer::isAvailable() && AiTextRecognizer::recognize(mImage, text, aiError) && !text.trimmed().isEmpty()) {
		emit recognized(text, QStringLiteral("AI, offline"), QString());
		return;
	}
#endif

	// The AI reader is missing or found nothing, the Windows reader is the fallback
	text = recognizeBest(mImage, language, error);
	emit recognized(text, language, error);
}
