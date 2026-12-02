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

#ifndef KIMAGEANNOTATOR_ANNOTATIONSECUREBLUR_H
#define KIMAGEANNOTATOR_ANNOTATIONSECUREBLUR_H

#include "AbstractAnnotationObfuscate.h"

namespace kImageAnnotator {

// Big blocks with noise: the original detail is gone, so it cannot be brought back by sharpening or AI
class AnnotationSecureBlur : public AbstractAnnotationObfuscate
{
public:
	AnnotationSecureBlur(const QPointF &startPosition, const ObfuscatePropertiesPtr &properties);
	AnnotationSecureBlur(const AnnotationSecureBlur &other);
	~AnnotationSecureBlur() override = default;
	Tools toolType() const override;

protected:
	QImage obfuscateBackground(const QImage &sceneBehindItem) const override;
};

} // namespace kImageAnnotator

#endif //KIMAGEANNOTATOR_ANNOTATIONSECUREBLUR_H
