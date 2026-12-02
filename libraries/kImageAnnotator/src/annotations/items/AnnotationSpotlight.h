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

#ifndef KIMAGEANNOTATOR_ANNOTATIONSPOTLIGHT_H
#define KIMAGEANNOTATOR_ANNOTATIONSPOTLIGHT_H

#include "AbstractAnnotationRect.h"

namespace kImageAnnotator {

// Draw a box: everything outside of the box gets darker. The dark layer itself is painted by the AnnotationArea.
class AnnotationSpotlight : public AbstractAnnotationRect
{
Q_OBJECT
public:
	AnnotationSpotlight(const QPointF &startPosition, const PropertiesPtr &properties);
	AnnotationSpotlight(const AnnotationSpotlight &other);
	~AnnotationSpotlight() override = default;
	Tools toolType() const override;
	QPainterPath shape() const override;
	QRectF spotlightRect() const;
	qreal darkness() const;

protected:
	void updateShape() override;
	void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
};

} // namespace kImageAnnotator

#endif //KIMAGEANNOTATOR_ANNOTATIONSPOTLIGHT_H
