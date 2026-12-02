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


#include "CaptureBar.h"

#include <QHBoxLayout>
#include <QToolButton>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QGuiApplication>
#include <QScreen>

CaptureBar::CaptureBar(QWidget *parent) :
	QWidget(parent, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint),
	mTimerButton(nullptr)
{
	setAttribute(Qt::WA_TranslucentBackground);

	auto layout = new QHBoxLayout(this);
	layout->setContentsMargins(12, 8, 12, 8);
	layout->setSpacing(2);

	addButton(tr("Area"), tr("Select an area of the screen"), &CaptureBar::areaRequested);
	addButton(tr("Window"), tr("Capture the window you are using. Turn on the timer to have time to switch to it."), &CaptureBar::windowRequested);
	addButton(tr("Screen"), tr("Capture the whole screen"), &CaptureBar::fullScreenRequested);
	addButton(tr("Scroll"), tr("Select an area that scrolls and join the parts into one tall picture"), &CaptureBar::scrollRequested);

	mTimerButton = new QToolButton(this);
	mTimerButton->setText(tr("3s Timer"));
	mTimerButton->setToolTip(tr("Wait 3 seconds before capturing"));
	mTimerButton->setCheckable(true);
	mTimerButton->setCursor(Qt::PointingHandCursor);
	mTimerButton->setProperty("barButton", true);
	layout->addWidget(mTimerButton);

	addButton(tr("Text"), tr("Select an area and copy the text in it"), &CaptureBar::textRequested);
	addButton(tr("QR"), tr("Select an area and read the QR code in it"), &CaptureBar::qrRequested);

	auto closeButton = new QToolButton(this);
	closeButton->setText(QString(QChar(0x2715)));
	closeButton->setToolTip(tr("Close this bar"));
	closeButton->setCursor(Qt::PointingHandCursor);
	closeButton->setProperty("barButton", true);
	connect(closeButton, &QToolButton::clicked, this, &QWidget::hide);
	layout->addWidget(closeButton);
}

int CaptureBar::delaySeconds() const
{
	return mTimerButton->isChecked() ? 3 : 0;
}

void CaptureBar::showAtBottom()
{
	adjustSize();
	auto screen = QGuiApplication::primaryScreen();
	if (screen != nullptr && !isVisible()) {
		auto area = screen->availableGeometry();
		move(area.center().x() - width() / 2, area.bottom() - height() - 40);
	}
	show();
	raise();
}

QToolButton *CaptureBar::addButton(const QString &text, const QString &tip, void (CaptureBar::*signal)())
{
	auto button = new QToolButton(this);
	button->setText(text);
	button->setToolTip(tip);
	button->setCursor(Qt::PointingHandCursor);
	button->setProperty("barButton", true);
	connect(button, &QToolButton::clicked, this, signal);
	layout()->addWidget(button);
	return button;
}

void CaptureBar::paintEvent(QPaintEvent *)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	QPainterPath path;
	path.addRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 16, 16);
	painter.fillPath(path, palette().color(QPalette::Window));
	painter.setPen(palette().color(QPalette::Mid));
	painter.drawPath(path);
}

void CaptureBar::mousePressEvent(QMouseEvent *event)
{
	if (event->button() == Qt::LeftButton) {
		mDragOffset = event->globalPos() - frameGeometry().topLeft();
	}
}

void CaptureBar::mouseMoveEvent(QMouseEvent *event)
{
	if (event->buttons() & Qt::LeftButton) {
		move(event->globalPos() - mDragOffset);
	}
}
