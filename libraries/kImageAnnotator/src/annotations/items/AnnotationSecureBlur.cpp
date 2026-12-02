/*
 * Copyright (C) 2020 Damir Porobic <damir.porobic@gmx.com>
 *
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

#include "AnnotationSecureBlur.h"

namespace kImageAnnotator {

AnnotationSecureBlur::AnnotationSecureBlur(const QPointF &startPosition, const ObfuscatePropertiesPtr &properties) :
	AbstractAnnotationObfuscate(startPosition, properties)
{
}

AnnotationSecureBlur::AnnotationSecureBlur(const AnnotationSecureBlur &other) :
	AbstractAnnotationObfuscate(other)
{
}

Tools AnnotationSecureBlur::toolType() const
{
	return Tools::SecureBlur;
}

QImage AnnotationSecureBlur::obfuscateBackground(const QImage &sceneBehindItem) const
{
	auto source = sceneBehindItem.convertToFormat(QImage::Format_ARGB32);
	QImage result(source.size(), QImage::Format_ARGB32);
	auto block = qMax(12, obfuscateProperties()->factor() * 2);

	for (int by = 0; by < source.height(); by += block) {
		for (int bx = 0; bx < source.width(); bx += block) {
			auto endX = qMin(bx + block, source.width());
			auto endY = qMin(by + block, source.height());
			qint64 r = 0, g = 0, b = 0, count = 0;
			for (int y = by; y < endY; ++y) {
				for (int x = bx; x < endX; ++x) {
					auto pixel = source.pixel(x, y);
					r += qRed(pixel);
					g += qGreen(pixel);
					b += qBlue(pixel);
					++count;
				}
			}
			count = qMax<qint64>(count, 1);
			for (int y = by; y < endY; ++y) {
				for (int x = bx; x < endX; ++x) {
					// Fixed pattern noise, so the result looks the same every time it is drawn
					auto noise = static_cast<int>(((static_cast<quint32>(x) * 73856093u) ^ (static_cast<quint32>(y) * 19349663u)) % 25u) - 12;
					result.setPixel(x, y, qRgb(qBound(0, int(r / count) + noise, 255), qBound(0, int(g / count) + noise, 255), qBound(0, int(b / count) + noise, 255)));
				}
			}
		}
	}

	return result.convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

} // namespace kImageAnnotator
