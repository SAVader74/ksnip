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
	// The pointer stays where the user first clicked (tail of the arrow), the number follows the mouse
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

void AnnotationArrowNumber::updateShape()
{
	// Arrow runs from the click (mPointer) to the edge of the circle, head touches the circle
	QLineF toCircle(mPointer, mRect->center());
	auto radius = mRect->width() / 2;
	auto length = toCircle.length() - radius;
	if (length < 1.0) {
		length = 1.0;
	}
	toCircle.setLength(length);
	auto tip = toCircle.p2();

	QLineF shaft(mPointer, tip);
	shaft.setLength(qMax(0.0, length - 5));

	auto arrow = AnnotationShapeCreator::createArrowHead(properties()->width() / 2);
	arrow = AnnotationShapeCreator::translate(arrow, tip, -QLineF(mPointer, tip).angle());

	mArrowShape = QPainterPath(shaft.p1());
	mArrowShape.setFillRule(Qt::WindingFill);
	mArrowShape.lineTo(shaft.p2());
	mArrowShape.addPolygon(arrow);

	QPainterPath path(mArrowShape);
	path.addEllipse(*mRect);
	path.closeSubpath();
	setShape(path);
}

} // namespace kImageAnnotator
