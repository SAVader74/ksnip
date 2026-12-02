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

#include "ImageBeautifier.h"

#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QCoreApplication>

namespace {
// Average colour of the outermost pixels of the picture
QColor edgeColor(const QImage &image)
{
	qint64 r = 0, g = 0, b = 0, n = 0;
	auto add = [&](int x, int y) { auto c = image.pixelColor(x, y); r += c.red(); g += c.green(); b += c.blue(); ++n; };
	for (int x = 0; x < image.width(); x += qMax(1, image.width() / 60)) { add(x, 0); add(x, image.height() - 1); }
	for (int y = 0; y < image.height(); y += qMax(1, image.height() / 60)) { add(0, y); add(image.width() - 1, y); }
	return n == 0 ? QColor(Qt::white) : QColor(static_cast<int>(r / n), static_cast<int>(g / n), static_cast<int>(b / n));
}

QImage coverFill(const QImage &source, const QSize &size)
{
	auto scaled = source.scaled(size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
	return scaled.copy((scaled.width() - size.width()) / 2, (scaled.height() - size.height()) / 2, size.width(), size.height());
}
}

QList<BeautifyPreset> ImageBeautifier::presets()
{
	auto name = [](const char *text) { return QCoreApplication::translate("ImageBeautifier", text); };
	auto p = [&](const char *n, uint colour) { return BeautifyPreset{ name(n), QColor::fromRgb(colour), QColor::fromRgb(colour), false, 7 }; };
	auto g = [&](const char *n, uint from, uint to) { return BeautifyPreset{ name(n), QColor::fromRgb(from), QColor::fromRgb(to), false, 0 }; };
	return {
		g("Ocean", 0x36d1dc, 0x5b86e5), g("Sunset", 0xff9a5a, 0xe84a8a), g("Violet", 0x8e6bff, 0x4a2fc4), g("Mint", 0x7ee8b0, 0x2aa88a),
		g("Aurora", 0x7cf7d4, 0x7b5cff), g("Candy", 0xff7eb3, 0xff758c), g("Peach", 0xffd1a9, 0xff8fa3), g("Flame", 0xf12711, 0xf5af19),
		g("Sky", 0x56ccf2, 0x2f80ed), g("Lagoon", 0x43cea2, 0x185a9d), g("Berry", 0x8e2de2, 0x4a00e0), g("Cherry", 0xeb3349, 0xf45c43),
		g("Fresh", 0xa8ff78, 0x78ffd6), g("Lemon", 0xfceabb, 0xf8b500), g("Cotton", 0xfbc2eb, 0xa6c1ee), g("Rose", 0xf4c4f3, 0xfc67fa),
		g("Dusk", 0x2b5876, 0x4e4376), g("Forest", 0x134e5e, 0x71b280), g("Midnight", 0x0f2027, 0x2c5364), g("Graphite", 0x232526, 0x5a5d60),
		g("Slate", 0x4a5568, 0x1f2530), g("Soft white", 0xf6f7fb, 0xdde1ea), g("Paper", 0xffffff, 0xf0f0f0), g("Ink", 0x111111, 0x000000),
		{ name("Blurred screenshot"), QColor(), QColor(), false, 2 },
		{ name("Dark blurred screenshot"), QColor(), QColor(), false, 3 },
		{ name("Wallpaper"), QColor(), QColor(), false, 4 },
		{ name("Blurred wallpaper"), QColor(), QColor(), false, 5 },
		{ name("Your own picture"), QColor(), QColor(), false, 6 },
		{ name("Transparent"), QColor(), QColor(), true, 1 },
		p("Black", 0x111111), p("White", 0xffffff), p("Red", 0xe5484d), p("Orange", 0xf76b15), p("Yellow", 0xf5d90a), p("Green", 0x30a46c), p("Blue", 0x0091ff), p("Purple", 0x8e4ec6),
		p("Graphite", 0x2a2a2e), p("Light grey", 0xf1f3f5), p("Pink", 0xffb3b8), p("Peach", 0xffcf99), p("Cream", 0xfff2a8), p("Light green", 0xb6e9c8), p("Light blue", 0xb3dcff), p("Lilac", 0xd8c3f5),
	};
}

QStringList ImageBeautifier::ratioNames()
{
	return { QCoreApplication::translate("ImageBeautifier", "Automatic"), QStringLiteral("16:9"), QStringLiteral("9:16"), QStringLiteral("1:1"), QStringLiteral("4:3"), QStringLiteral("3:4"), QStringLiteral("4:5") };
}

QImage ImageBeautifier::apply(const QImage &image, const BeautifyOptions &options)
{
	if (image.isNull()) {
		return image;
	}

	auto presets = ImageBeautifier::presets();
	auto preset = presets.value(qBound(0, options.preset, presets.size() - 1));
	auto padding = qMax(0, options.padding);
	auto radius = qMax(0, options.cornerRadius);
	auto shadow = qMax(0, options.shadow);

	// The picture sits in the middle, the canvas grows to the chosen shape
	auto inset = qMax(0, options.inset);
	int width = image.width() + 2 * (padding + inset);
	int height = image.height() + 2 * (padding + inset);
	static const double ratios[] = { 0, 16.0 / 9, 9.0 / 16, 1.0, 4.0 / 3, 3.0 / 4, 4.0 / 5 };
	auto ratio = ratios[qBound(0, options.ratio, 6)];
	if (ratio > 0) {
		if (static_cast<double>(width) / height < ratio) { width = qRound(height * ratio); }
		else { height = qRound(width / ratio); }
	}
	QImage result(width, height, QImage::Format_ARGB32_Premultiplied);
	result.fill(Qt::transparent);

	QPainter painter(&result);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setRenderHint(QPainter::SmoothPixmapTransform);

	if ((preset.kind >= 4 && preset.kind <= 6) && !options.background.isNull()) {
		auto base = options.background;
		if (preset.kind == 5) { base = base.scaled(qMax(4, base.width() / 24), qMax(4, base.height() / 24), Qt::KeepAspectRatio, Qt::SmoothTransformation); }
		painter.drawImage(0, 0, coverFill(base, QSize(width, height)));
	} else if ((preset.kind >= 4 && preset.kind <= 6)) {
		painter.fillRect(result.rect(), QColor(0x3a, 0x3f, 0x4b));
	} else if (preset.kind == 2 || preset.kind == 3) {
		// A heavily blurred, enlarged copy of the screenshot itself
		auto tiny = image.scaled(qMax(4, width / 28), qMax(4, height / 28), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
		auto blurred = tiny.scaled(width, height, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
		painter.drawImage(QPointF((width - blurred.width()) / 2.0, (height - blurred.height()) / 2.0), blurred);
		if (preset.kind == 3) { painter.fillRect(result.rect(), QColor(0, 0, 0, 120)); }
	} else if (!preset.transparent && (padding > 0 || ratio > 0)) {
		QLinearGradient gradient(0, 0, result.width(), result.height());
		gradient.setColorAt(0, preset.from);
		gradient.setColorAt(1, preset.to);
		painter.fillRect(result.rect(), gradient);
	}

	QRectF imageRect((width - image.width()) / 2.0, (height - image.height()) / 2.0, image.width(), image.height());

	// The frame (inset) sits between the shadow and the picture
	QRectF frameRect = imageRect.adjusted(-inset, -inset, inset, inset);
	auto frameRadius = radius + inset * 0.5;

	if (shadow > 0) {
		painter.setPen(Qt::NoPen);
		auto yOffset = shadow / 3.0;
		for (int i = shadow; i > 0; --i) {
			auto strength = 1.0 - static_cast<double>(i) / shadow;
			painter.setBrush(QColor(0, 0, 0, static_cast<int>(2 + 22.0 * strength * strength)));
			painter.drawRoundedRect(frameRect.adjusted(-i, -i + yOffset, i, i + yOffset), frameRadius + i, frameRadius + i);
		}
	}

	if (inset > 0) {
		painter.setPen(Qt::NoPen);
		painter.setBrush(options.autoBalance ? edgeColor(image) : QColor(255, 255, 255, 235));
		painter.drawRoundedRect(frameRect, frameRadius, frameRadius);
	}

	QPainterPath clip;
	clip.addRoundedRect(imageRect, radius, radius);
	painter.setClipPath(clip);
	painter.drawImage(imageRect.topLeft(), image);

	painter.end();
	return result;
}
