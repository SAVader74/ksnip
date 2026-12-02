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

#ifndef KIMAGEANNOTATOR_ANNOTATIONOUTLINETEXT_H
#define KIMAGEANNOTATOR_ANNOTATIONOUTLINETEXT_H

#include "AnnotationText.h"

namespace kImageAnnotator {

// Text with a thin outline in the opposite shade (light text gets a dark outline), readable on any picture
class AnnotationOutlineText : public AnnotationText
{
Q_OBJECT
public:
	AnnotationOutlineText(const QPointF &startPosition, const TextPropertiesPtr &properties);
	AnnotationOutlineText(const AnnotationOutlineText &other);
	~AnnotationOutlineText() override = default;
	Tools toolType() const override;
};

} // namespace kImageAnnotator

#endif //KIMAGEANNOTATOR_ANNOTATIONOUTLINETEXT_H
