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

#include "AnnotationArrowNumber.h"

namespace kImageAnnotator {

AnnotationArrowNumber::AnnotationArrowNumber(const QPointF &startPosition, const TextPropertiesPtr &properties) :
	AnnotationNumberArrow(startPosition, properties)
{
}

AnnotationArrowNumber::AnnotationArrowNumber(const AnnotationArrowNumber &other) :
	AnnotationNumberArrow(other)
{
}

Tools AnnotationArrowNumber::toolType() const
{
	return Tools::ArrowNumber;
}

void AnnotationArrowNumber::addPoint(const QPointF &position, bool modified)
{
	Q_UNUSED(modified);
	// The arrowhead stays where the user first clicked, the number circle follows the mouse
	prepareGeometryChange();
	mRect->moveCenter(position);
	updateShape();
}

void AnnotationArrowNumber::finish()
{
	// A plain click without dragging would put the circle on top of the tail, move it away a little
	if (mRect->contains(mPointer) && QLineF(mPointer, mRect->center()).length() < 1.0) {
		prepareGeometryChange();
		mRect->moveCenter(mPointer + QPointF(mRect->width() * 2.0, -mRect->width() * 2.0));
		updateShape();
	}
	AbstractAnnotationItem::finish();
}

} // namespace kImageAnnotator
