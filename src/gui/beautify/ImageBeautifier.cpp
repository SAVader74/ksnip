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
	return {
		{ QCoreApplication::translate("ImageBeautifier", "Ocean"), QColor(0x36, 0xd1, 0xdc), QColor(0x5b, 0x86, 0xe5), false },
		{ QCoreApplication::translate("ImageBeautifier", "Sunset"), QColor(0xff, 0x9a, 0x5a), QColor(0xe8, 0x4a, 0x8a), false },
		{ QCoreApplication::translate("ImageBeautifier", "Violet"), QColor(0x8e, 0x6b, 0xff), QColor(0x4a, 0x2f, 0xc4), false },
		{ QCoreApplication::translate("ImageBeautifier", "Mint"), QColor(0x7e, 0xe8, 0xb0), QColor(0x2a, 0xa8, 0x8a), false },
		{ QCoreApplication::translate("ImageBeautifier", "Slate"), QColor(0x4a, 0x55, 0x68), QColor(0x1f, 0x25, 0x30), false },
		{ QCoreApplication::translate("ImageBeautifier", "Soft white"), QColor(0xf6, 0xf7, 0xfb), QColor(0xdd, 0xe1, 0xea), false },
		{ QCoreApplication::translate("ImageBeautifier", "Transparent"), QColor(), QColor(), true },
	};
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

	// Leave room for the shadow even when there is no padding
	auto outer = padding;
	QImage result(image.width() + 2 * outer, image.height() + 2 * outer, QImage::Format_ARGB32_Premultiplied);
	result.fill(Qt::transparent);

	QPainter painter(&result);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setRenderHint(QPainter::SmoothPixmapTransform);

	if (!preset.transparent && padding > 0) {
		QLinearGradient gradient(0, 0, result.width(), result.height());
		gradient.setColorAt(0, preset.from);
		gradient.setColorAt(1, preset.to);
		painter.fillRect(result.rect(), gradient);
	}

	QRectF imageRect(outer, outer, image.width(), image.height());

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
