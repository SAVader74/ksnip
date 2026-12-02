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


#ifndef KSNIP_CAPTUREBAR_H
#define KSNIP_CAPTUREBAR_H

#include <QWidget>
#include <QPoint>

class QToolButton;

// Small floating bar to pick what to capture: area, window, whole screen, scrolling page, text or QR code
class CaptureBar : public QWidget
{
Q_OBJECT
public:
	explicit CaptureBar(QWidget *parent = nullptr);
	int delaySeconds() const;
	void showAtBottom();

signals:
	void areaRequested();
	void windowRequested();
	void fullScreenRequested();
	void scrollRequested();
	void textRequested();
	void qrRequested();

protected:
	void paintEvent(QPaintEvent *event) override;
	void mousePressEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;

private:
	QToolButton *mTimerButton;
	QPoint mDragOffset;

	QToolButton *addButton(const QString &text, const QString &tip, void (CaptureBar::*signal)());
};

#endif //KSNIP_CAPTUREBAR_H
