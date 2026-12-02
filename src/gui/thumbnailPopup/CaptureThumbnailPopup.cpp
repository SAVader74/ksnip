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

#include "CaptureThumbnailPopup.h"

#include <QApplication>
#include <QDrag>
#include <QDateTime>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QScreen>
#include <QStandardPaths>
#include <QToolButton>
#include <QUrl>

namespace {
const int Margin = 14;       // room for the shadow
const int PreviewWidth = 440;
const int PreviewHeight = 170;
const int Radius = 14;
const int ButtonRowHeight = 44;
const int CloseAfterMs = 8000;
}

CaptureThumbnailPopup::CaptureThumbnailPopup(const QImage &image, QWidget *parent) :
	QWidget(parent),
	mImage(image),
	mIsHovered(false),
	mIsSwiping(false)
{
	setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus);
	setAttribute(Qt::WA_TranslucentBackground);
	setAttribute(Qt::WA_ShowWithoutActivating);
	setAttribute(Qt::WA_DeleteOnClose);
	setMouseTracking(true);

	auto dpr = devicePixelRatioF();
	auto scaled = mImage.scaled(QSize(PreviewWidth, PreviewHeight) * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
	scaled.setDevicePixelRatio(dpr);
	mPreview = QPixmap::fromImage(scaled);

	auto previewSize = mPreview.size() / dpr;
	auto cardWidth = PreviewWidth + 2 * 12;
	mPreviewRect = QRect(Margin + (cardWidth - previewSize.width()) / 2, Margin + 12, previewSize.width(), previewSize.height());

	setFixedSize(cardWidth + 2 * Margin, previewSize.height() + 12 + ButtonRowHeight + 12 + 2 * Margin);

	auto layout = new QHBoxLayout();
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);

	auto addButton = [this, layout](const QString &text, const QString &tip, void (CaptureThumbnailPopup::*signal)()) {
		auto button = new QToolButton(this);
		button->setText(text);
		button->setToolTip(tip);
		button->setCursor(Qt::PointingHandCursor);
		button->setToolButtonStyle(Qt::ToolButtonTextOnly);
		button->setMinimumWidth(46);
		connect(button, &QToolButton::clicked, this, signal);
		connect(button, &QToolButton::clicked, this, &QWidget::close);
		layout->addWidget(button);
	};

	addButton(tr("Copy"), tr("Copy to clipboard"), &CaptureThumbnailPopup::copyRequested);
	addButton(tr("Save"), tr("Save the image"), &CaptureThumbnailPopup::saveRequested);
	addButton(tr("Edit"), tr("Open in the editor"), &CaptureThumbnailPopup::editRequested);
	addButton(tr("OCR"), tr("OCR: read the text in the image and copy it"), &CaptureThumbnailPopup::textRequested);
	addButton(tr("Beautify"), tr("Add a background, rounded corners and shadow"), &CaptureThumbnailPopup::beautifyRequested);
	addButton(tr("Pin"), tr("Pin the picture to the screen, always on top"), &CaptureThumbnailPopup::pinRequested);
	addButton(tr("Upload"), tr("Upload the picture"), &CaptureThumbnailPopup::uploadRequested);

	auto closeButton = new QToolButton(this);
	auto isDark = palette().color(QPalette::Window).lightness() < 128;
	closeButton->setIcon(QIcon(isDark ? QStringLiteral(":/icons/dark/tabclose.svg") : QStringLiteral(":/icons/light/tabclose.svg")));
	closeButton->setIconSize(QSize(12, 12));
	closeButton->setToolTip(tr("Close"));
	closeButton->setCursor(Qt::PointingHandCursor);
	connect(closeButton, &QToolButton::clicked, this, &QWidget::close);
	layout->addStretch();
	layout->addWidget(closeButton);

	auto outer = new QVBoxLayout(this);
	outer->setContentsMargins(Margin + 12, Margin + 12 + previewSize.height() + 8, Margin + 12, Margin + 12);
	outer->addLayout(layout);

	mCloseTimer.setSingleShot(true);
	connect(&mCloseTimer, &QTimer::timeout, this, &QWidget::close);
}

void CaptureThumbnailPopup::showInCorner()
{
	auto area = QGuiApplication::primaryScreen()->availableGeometry();
	move(area.right() - width() - 6, area.bottom() - height() - 6);

	setWindowOpacity(0.0);
	show();

	auto fade = new QPropertyAnimation(this, "windowOpacity", this);
	fade->setDuration(180);
	fade->setStartValue(0.0);
	fade->setEndValue(1.0);
	fade->start(QAbstractAnimation::DeleteWhenStopped);

	mCloseTimer.start(CloseAfterMs);
}

void CaptureThumbnailPopup::paintEvent(QPaintEvent *)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);

	auto card = QRectF(rect()).adjusted(Margin, Margin, -Margin, -Margin);

	// Soft shadow made of a few stacked translucent rounded rectangles
	painter.setPen(Qt::NoPen);
	for (int i = Margin; i > 0; --i) {
		painter.setBrush(QColor(0, 0, 0, 3 + (Margin - i)));
		painter.drawRoundedRect(card.adjusted(-i, -i + 3, i, i + 3), Radius + i, Radius + i);
	}

	painter.setBrush(palette().color(QPalette::Window));
	painter.setPen(QPen(palette().color(QPalette::Mid), 1));
	painter.drawRoundedRect(card, Radius, Radius);

	QPainterPath clip;
	clip.addRoundedRect(mPreviewRect, 8, 8);
	painter.setClipPath(clip);
	painter.drawPixmap(mPreviewRect, mPreview);
}

void CaptureThumbnailPopup::enterEvent(QEvent *)
{
	mIsHovered = true;
	mCloseTimer.stop();
}

void CaptureThumbnailPopup::leaveEvent(QEvent *)
{
	mIsHovered = false;
	mCloseTimer.start(CloseAfterMs / 2);
}

void CaptureThumbnailPopup::mousePressEvent(QMouseEvent *event)
{
	mPressPos = event->pos();
	mPressGlobalPos = event->globalPos();
	mStartWindowPos = pos();
	mIsSwiping = false;
}

void CaptureThumbnailPopup::mouseMoveEvent(QMouseEvent *event)
{
	if (mIsSwiping) {
		// Follow the finger or mouse to the right, never to the left of the start
		move(mStartWindowPos.x() + qMax(0, event->globalPos().x() - mPressGlobalPos.x()), mStartWindowPos.y());
		setWindowOpacity(qBound(0.25, 1.0 - (pos().x() - mStartWindowPos.x()) / 300.0, 1.0));
		return;
	}

	auto delta = event->globalPos() - mPressGlobalPos;
	if ((event->buttons() & Qt::LeftButton) && mPreviewRect.contains(mPressPos)
		&& delta.manhattanLength() > QApplication::startDragDistance() && delta.x() > 2 * qAbs(delta.y())) {
		// A sideways swipe to the right dismisses the preview
		mIsSwiping = true;
		mCloseTimer.stop();
		return;
	}

	if ((event->buttons() & Qt::LeftButton) && mPreviewRect.contains(mPressPos)
		&& (event->pos() - mPressPos).manhattanLength() > QApplication::startDragDistance()) {
		startDrag();
	}
}

void CaptureThumbnailPopup::mouseReleaseEvent(QMouseEvent *)
{
	if (!mIsSwiping) {
		return;
	}
	mIsSwiping = false;
	if (pos().x() - mStartWindowPos.x() > 90) {
		close();
	} else {
		move(mStartWindowPos);
		setWindowOpacity(1.0);
		mCloseTimer.start(CloseAfterMs / 2);
	}
}

void CaptureThumbnailPopup::mouseDoubleClickEvent(QMouseEvent *event)
{
	if (mPreviewRect.contains(event->pos())) {
		emit editRequested();
		close();
	}
}

void CaptureThumbnailPopup::startDrag()
{
	auto mimeData = new QMimeData;
	mimeData->setImageData(mImage);

	auto path = saveTemporaryFile();
	if (!path.isEmpty()) {
		mimeData->setUrls({ QUrl::fromLocalFile(path) });
	}

	auto drag = new QDrag(this);
	drag->setMimeData(mimeData);
	drag->setPixmap(mPreview.scaledToWidth(120, Qt::SmoothTransformation));
	mCloseTimer.stop();
	drag->exec(Qt::CopyAction);
	close();
}

QString CaptureThumbnailPopup::saveTemporaryFile() const
{
	auto dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
	auto path = dir + QStringLiteral("/ksnip-") + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")) + QStringLiteral(".png");
	return mImage.save(path, "PNG") ? path : QString();
}
