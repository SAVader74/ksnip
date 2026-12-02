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

#ifndef KIMAGEANNOTATOR_ANNOTATIONARROWNUMBER_H
#define KIMAGEANNOTATOR_ANNOTATIONARROWNUMBER_H

#include "src/annotations/items/AnnotationNumberArrow.h"

namespace kImageAnnotator {

// Click and drag: the arrow starts where you click and the number circle appears at the end of the arrow
class AnnotationArrowNumber : public AnnotationNumberArrow
{
Q_OBJECT
public:
	AnnotationArrowNumber(const QPointF &startPosition, const TextPropertiesPtr& properties);
	AnnotationArrowNumber(const AnnotationArrowNumber &other);
	~AnnotationArrowNumber() override = default;
	Tools toolType() const override;
	void addPoint(const QPointF &position, bool modified) override;
	void finish() override;

protected:
	void updateShape() override;
};

} // namespace kImageAnnotator

#endif //KIMAGEANNOTATOR_ANNOTATIONARROWNUMBER_H
