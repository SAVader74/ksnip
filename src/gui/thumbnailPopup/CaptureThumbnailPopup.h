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

#ifndef KSNIP_CAPTURETHUMBNAILPOPUP_H
#define KSNIP_CAPTURETHUMBNAILPOPUP_H

#include <QWidget>
#include <QImage>
#include <QPixmap>
#include <QTimer>
#include <QPoint>

/*
 * Small preview card shown in the bottom right corner after a capture, with
 * quick buttons and drag and drop of the image into other applications.
 */
class CaptureThumbnailPopup : public QWidget
{
	Q_OBJECT
public:
	explicit CaptureThumbnailPopup(const QImage &image, QWidget *parent = nullptr);
	void showInCorner();

signals:
	void copyRequested();
	void saveRequested();
	void editRequested();
	void beautifyRequested();
	void textRequested();
	void pinRequested();
	void uploadRequested();

protected:
	void paintEvent(QPaintEvent *event) override;
	void enterEvent(QEvent *event) override;
	void leaveEvent(QEvent *event) override;
	void mousePressEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;
	void mouseDoubleClickEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;

private:
	QImage mImage;
	QPixmap mPreview;
	QRect mPreviewRect;
	QTimer mCloseTimer;
	QPoint mPressPos;
	bool mIsHovered;
	bool mIsSwiping;
	QPoint mPressGlobalPos;
	QPoint mStartWindowPos;

	void startDrag();
	QString saveTemporaryFile() const;
};

#endif //KSNIP_CAPTURETHUMBNAILPOPUP_H
