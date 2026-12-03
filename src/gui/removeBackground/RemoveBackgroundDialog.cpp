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


#include "RemoveBackgroundDialog.h"

#include <QLabel>
#include <QSlider>
#include <QCheckBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QMouseEvent>
#include <QHash>
#include <QVector>
#include <QPoint>
#include <QtMath>
#include <queue>

namespace {

double colorDistance(QRgb a, const QColor &b)
{
	auto dr = qRed(a) - b.red();
	auto dg = qGreen(a) - b.green();
	auto db = qBlue(a) - b.blue();
	return qSqrt(double(dr * dr + dg * dg + db * db)) / 441.67 * 100.0;
}

} // namespace

RemoveBackgroundDialog::RemoveBackgroundDialog(const QImage &image, QWidget *parent) :
	QDialog(parent),
	mImage(image.convertToFormat(QImage::Format_ARGB32)),
	mColor(edgeColor(image)),
	mSeed(-1, -1),
	mPreview(new QLabel(this)),
	mColorLabel(new QLabel(this)),
	mToleranceSlider(new QSlider(Qt::Horizontal, this)),
	mEdgesOnlyCheck(new QCheckBox(tr("Only remove what is connected to the edges or the spot you clicked"), this))
{
	setWindowTitle(tr("Remove Background"));
	resize(760, 640);

	auto layout = new QVBoxLayout(this);

	auto hint = new QLabel(tr("The background is found from the colour along the edges. Click the picture to choose a different colour. Save as PNG to keep the transparency."), this);
	hint->setWordWrap(true);
	layout->addWidget(hint);

	mPreview->setAlignment(Qt::AlignCenter);
	mPreview->setMinimumSize(400, 300);
	mPreview->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	mPreview->setCursor(Qt::CrossCursor);
	mPreview->installEventFilter(this);
	layout->addWidget(mPreview, 1);

	auto row = new QHBoxLayout;
	row->addWidget(new QLabel(tr("Background colour:"), this));
	mColorLabel->setFixedSize(32, 20);
	row->addWidget(mColorLabel);
	row->addSpacing(16);
	row->addWidget(new QLabel(tr("Amount:"), this));
	mToleranceSlider->setRange(1, 60);
	mToleranceSlider->setValue(12);
	mToleranceSlider->setToolTip(tr("Higher removes more shades close to the background colour"));
	row->addWidget(mToleranceSlider, 1);
	layout->addLayout(row);

	mEdgesOnlyCheck->setChecked(true);
	mEdgesOnlyCheck->setToolTip(tr("Turn off to remove this colour everywhere, also inside the picture"));
	layout->addWidget(mEdgesOnlyCheck);

	auto buttons = new QHBoxLayout;
	buttons->addStretch(1);
	auto ok = new QPushButton(tr("Remove Background"), this);
	ok->setDefault(true);
	auto cancel = new QPushButton(tr("Cancel"), this);
	buttons->addWidget(ok);
	buttons->addWidget(cancel);
	layout->addLayout(buttons);

	connect(ok, &QPushButton::clicked, this, &QDialog::accept);
	connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
	connect(mToleranceSlider, &QSlider::valueChanged, this, [this]() { update(); });
	connect(mEdgesOnlyCheck, &QCheckBox::toggled, this, [this]() { update(); });

	update();
}

QImage RemoveBackgroundDialog::result() const
{
	return mResult;
}

QColor RemoveBackgroundDialog::edgeColor(const QImage &image)
{
	auto source = image.convertToFormat(QImage::Format_ARGB32);
	if (source.isNull()) {
		return Qt::white;
	}
	QHash<QRgb, int> counts;
	auto count = [&](int x, int y) { counts[source.pixel(x, y) & 0xFFF8F8F8] += 1; };
	for (int x = 0; x < source.width(); ++x) {
		count(x, 0);
		count(x, source.height() - 1);
	}
	for (int y = 0; y < source.height(); ++y) {
		count(0, y);
		count(source.width() - 1, y);
	}
	QRgb best = 0xFFFFFFFF;
	int bestCount = -1;
	for (auto it = counts.constBegin(); it != counts.constEnd(); ++it) {
		if (it.value() > bestCount) {
			bestCount = it.value();
			best = it.key();
		}
	}
	return QColor(qRed(best) | 4, qGreen(best) | 4, qBlue(best) | 4);
}

QImage RemoveBackgroundDialog::removeBackground(const QImage &image, const QColor &color, int tolerance, bool onlyFromEdges, const QPoint &seed)
{
	auto result = image.convertToFormat(QImage::Format_ARGB32);
	auto width = result.width();
	auto height = result.height();
	if (width == 0 || height == 0) {
		return result;
	}

	const double feather = qMax(3.0, tolerance * 0.6);
	QVector<double> distance(width * height);
	for (int y = 0; y < height; ++y) {
		auto line = reinterpret_cast<const QRgb *>(result.constScanLine(y));
		for (int x = 0; x < width; ++x) {
			distance[y * width + x] = colorDistance(line[x], color);
		}
	}

	// Pixels that are removed completely
	QVector<char> removed(width * height, 0);
	if (onlyFromEdges) {
		std::queue<int> pending;
		auto push = [&](int x, int y) {
			auto index = y * width + x;
			if (!removed[index] && distance[index] <= tolerance) {
				removed[index] = 1;
				pending.push(index);
			}
		};
		for (int x = 0; x < width; ++x) {
			push(x, 0);
			push(x, height - 1);
		}
		for (int y = 0; y < height; ++y) {
			push(0, y);
			push(width - 1, y);
		}
		if (seed.x() >= 0 && seed.y() >= 0 && seed.x() < width && seed.y() < height) {
			push(seed.x(), seed.y());
		}
		while (!pending.empty()) {
			auto index = pending.front();
			pending.pop();
			auto x = index % width;
			auto y = index / width;
			if (x > 0) push(x - 1, y);
			if (x < width - 1) push(x + 1, y);
			if (y > 0) push(x, y - 1);
			if (y < height - 1) push(x, y + 1);
		}
	} else {
		for (int i = 0; i < width * height; ++i) {
			removed[i] = distance[i] <= tolerance ? 1 : 0;
		}
	}

	for (int y = 0; y < height; ++y) {
		auto line = reinterpret_cast<QRgb *>(result.scanLine(y));
		for (int x = 0; x < width; ++x) {
			auto index = y * width + x;
			if (removed[index]) {
				line[x] = 0x00000000;
				continue;
			}
			// Soft edge: a pixel next to a removed one that is only a little different gets partly see-through
			bool nextToRemoved = (x > 0 && removed[index - 1]) || (x < width - 1 && removed[index + 1]) || (y > 0 && removed[index - width]) || (y < height - 1 && removed[index + width]);
			if (nextToRemoved && distance[index] < tolerance + feather) {
				auto alpha = qBound(0.0, (distance[index] - tolerance) / feather, 1.0);
				line[x] = qRgba(qRed(line[x]), qGreen(line[x]), qBlue(line[x]), qRound(qAlpha(line[x]) * alpha));
			}
		}
	}
	return result;
}

void RemoveBackgroundDialog::update()
{
	mResult = removeBackground(mImage, mColor, mToleranceSlider->value(), mEdgesOnlyCheck->isChecked(), mSeed);
	QPixmap swatch(mColorLabel->size());
	swatch.fill(mColor);
	mColorLabel->setPixmap(swatch);
	mPreview->setPixmap(checkerPreview(mResult));
}

QPixmap RemoveBackgroundDialog::checkerPreview(const QImage &image) const
{
	auto target = mPreview->size().expandedTo(QSize(100, 100)) - QSize(4, 4);
	auto scaled = image.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation);
	QPixmap pixmap(scaled.size());
	QPainter painter(&pixmap);
	const int tile = 10;
	for (int y = 0; y < pixmap.height(); y += tile) {
		for (int x = 0; x < pixmap.width(); x += tile) {
			painter.fillRect(x, y, tile, tile, ((x / tile + y / tile) % 2 == 0) ? QColor(200, 200, 200) : QColor(255, 255, 255));
		}
	}
	painter.drawImage(0, 0, scaled);
	return pixmap;
}

void RemoveBackgroundDialog::pickColorAt(const QPoint &labelPos)
{
	auto pixmap = mPreview->pixmap();
	if (pixmap == nullptr || pixmap->isNull()) {
		return;
	}
	auto offsetX = (mPreview->width() - pixmap->width()) / 2;
	auto offsetY = (mPreview->height() - pixmap->height()) / 2;
	auto x = labelPos.x() - offsetX;
	auto y = labelPos.y() - offsetY;
	if (x < 0 || y < 0 || x >= pixmap->width() || y >= pixmap->height()) {
		return;
	}
	auto imageX = qBound(0, x * mImage.width() / pixmap->width(), mImage.width() - 1);
	auto imageY = qBound(0, y * mImage.height() / pixmap->height(), mImage.height() - 1);
	mColor = QColor(mImage.pixel(imageX, imageY));
	mSeed = QPoint(imageX, imageY);
	update();
}

bool RemoveBackgroundDialog::eventFilter(QObject *watched, QEvent *event)
{
	if (watched == mPreview && event->type() == QEvent::MouseButtonPress) {
		pickColorAt(static_cast<QMouseEvent *>(event)->pos());
		return true;
	}
	return QDialog::eventFilter(watched, event);
}

void RemoveBackgroundDialog::resizeEvent(QResizeEvent *event)
{
	QDialog::resizeEvent(event);
	if (!mResult.isNull()) {
		mPreview->setPixmap(checkerPreview(mResult));
	}
}
