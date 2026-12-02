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

QList<BeautifyPreset> ImageBeautifier::presets()
{
	auto name = [](const char *text) { return QCoreApplication::translate("ImageBeautifier", text); };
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
		{ name("Transparent"), QColor(), QColor(), true, 1 },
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
	int width = image.width() + 2 * padding;
	int height = image.height() + 2 * padding;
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

	if (preset.kind == 2 || preset.kind == 3) {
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

	if (shadow > 0) {
		painter.setPen(Qt::NoPen);
		auto yOffset = shadow / 3.0;
		for (int i = shadow; i > 0; --i) {
			auto strength = 1.0 - static_cast<double>(i) / shadow;
			painter.setBrush(QColor(0, 0, 0, static_cast<int>(2 + 22.0 * strength * strength)));
			painter.drawRoundedRect(imageRect.adjusted(-i, -i + yOffset, i, i + yOffset), radius + i, radius + i);
		}
	}

	QPainterPath clip;
	clip.addRoundedRect(imageRect, radius, radius);
	painter.setClipPath(clip);
	painter.drawImage(imageRect.topLeft(), image);

	painter.end();
	return result;
}
