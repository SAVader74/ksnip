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

#include "BottomActionBar.h"

#include <QApplication>
#include <QDateTime>
#include <QDrag>
#include <QHBoxLayout>
#include <QMimeData>
#include <QMouseEvent>
#include <QPixmap>
#include <QStandardPaths>
#include <QToolButton>
#include <QUrl>

BottomActionBar::BottomActionBar(const QIcon &copyIcon, const QIcon &pinIcon, const QIcon &saveIcon, const QIcon &uploadIcon, QWidget *parent) :
	QWidget(parent),
	mDragButton(new QToolButton(this))
{
	auto layout = new QHBoxLayout(this);
	layout->setContentsMargins(8, 2, 8, 2);
	layout->setSpacing(4);

	auto addButton = [this, layout](const QIcon &icon, const QString &text, const QString &tip, void (BottomActionBar::*signal)()) {
		auto button = new QToolButton(this);
		button->setIcon(icon);
		button->setText(text);
		button->setToolTip(tip);
		button->setIconSize(QSize(18, 18));
		button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
		button->setCursor(Qt::PointingHandCursor);
		button->setProperty("barButton", true);
		connect(button, &QToolButton::clicked, this, signal);
		layout->addWidget(button);
	};

	layout->addStretch(1);

	mDragButton->setText(tr("Drag me"));
	mDragButton->setToolTip(tr("Drag the picture into another program, for example a chat or an email"));
	mDragButton->setCursor(Qt::OpenHandCursor);
	mDragButton->setProperty("dragPill", true);
	mDragButton->installEventFilter(this);
	layout->addWidget(mDragButton);

	layout->addStretch(1);

	addButton(copyIcon, tr("Copy"), tr("Copy to clipboard"), &BottomActionBar::copyRequested);
	addButton(pinIcon, tr("Pin"), tr("Pin the picture to the screen, always on top"), &BottomActionBar::pinRequested);
	addButton(saveIcon, tr("Save"), tr("Save the picture"), &BottomActionBar::saveRequested);
	addButton(uploadIcon, tr("Upload"), tr("Upload the picture"), &BottomActionBar::uploadRequested);
}

void BottomActionBar::setImageProvider(const std::function<QImage()> &provider)
{
	mImageProvider = provider;
}

bool BottomActionBar::eventFilter(QObject *watched, QEvent *event)
{
	if (watched == mDragButton) {
		if (event->type() == QEvent::MouseButtonPress) {
			mPressPos = static_cast<QMouseEvent *>(event)->pos();
		} else if (event->type() == QEvent::MouseMove) {
			auto mouse = static_cast<QMouseEvent *>(event);
			if ((mouse->buttons() & Qt::LeftButton) && (mouse->pos() - mPressPos).manhattanLength() > QApplication::startDragDistance()) {
				startDrag();
				return true;
			}
		}
	}
	return QWidget::eventFilter(watched, event);
}

void BottomActionBar::startDrag()
{
	if (!mImageProvider) {
		return;
	}
	auto image = mImageProvider();
	if (image.isNull()) {
		return;
	}

	auto mimeData = new QMimeData;
	mimeData->setImageData(image);
	auto path = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + QStringLiteral("/ksnip-") + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")) + QStringLiteral(".png");
	if (image.save(path, "PNG")) {
		mimeData->setUrls({ QUrl::fromLocalFile(path) });
	}

	auto drag = new QDrag(this);
	drag->setMimeData(mimeData);
	drag->setPixmap(QPixmap::fromImage(image).scaledToWidth(140, Qt::SmoothTransformation));
	drag->exec(Qt::CopyAction);
}
