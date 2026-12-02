/*
 * Copyright (C) 2019 Damir Porobic <damir.porobic@gmx.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "CustomToolButton.h"

#include <QPainter>
#include <QStylePainter>
#include <QStyleOptionToolButton>
#include <QApplication>
#include <QPolygonF>

namespace kImageAnnotator {

CustomToolButton::CustomToolButton(QWidget *parent) : QToolButton(parent)
{
	setCheckable(true);
	setAutoRaise(true);
	setIconSize(ScaledSizeProvider::scaledSize(QSize(24, 24)));
	setFocusPolicy(Qt::NoFocus);
	connect(this, &CustomToolButton::triggered, this, &CustomToolButton::setActiveAction);
}

void CustomToolButton::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);

	// The style hides the small drop down arrow of a selected button, so draw the button without it and add our own arrow
	QStylePainter stylePainter(this);
	QStyleOptionToolButton option;
	initStyleOption(&option);
	auto hasMenu = menu() != nullptr;
	option.features &= ~(QStyleOptionToolButton::HasMenu | QStyleOptionToolButton::MenuButtonPopup);
	stylePainter.drawComplexControl(QStyle::CC_ToolButton, option);

	if (hasMenu) {
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setPen(Qt::NoPen);
		painter.setBrush(QApplication::palette().color(QPalette::Window).lightness() < 128 ? QColor(0xcf, 0xd3, 0xdc) : QColor(0x4d, 0x52, 0x60));
		auto x = width() - 10.0;
		auto y = height() - 12.0;
		painter.drawPolygon(QPolygonF({QPointF(x, y), QPointF(x + 6, y), QPointF(x + 3, y + 3.5)}));
	}
}

void CustomToolButton::setButtonText(const QString &text)
{
	mButtonText = text;
	refreshText();
}

void CustomToolButton::setActiveAction(QAction *action)
{
	QToolButton::setDefaultAction(action);
	refreshText();
}

void CustomToolButton::trigger()
{
	if (defaultAction() != nullptr) {
		defaultAction()->trigger();
	}
}

void CustomToolButton::refreshText()
{
	QToolButton::setText(mButtonText);
}

void CustomToolButton::setMenu(QMenu *menu)
{
	setPopupMode(QToolButton::MenuButtonPopup);
	QToolButton::setMenu(menu);
	setActiveAction(menu->actions().first());
}

void CustomToolButton::setAction(QAction *action)
{
	setPopupMode(QToolButton::DelayedPopup);
	setDefaultAction(action);
}

} // namespace kImageAnnotator