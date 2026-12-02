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

#ifndef KSNIP_WINSCROLLCAPTURE_H
#define KSNIP_WINSCROLLCAPTURE_H

#include <QThread>
#include <QImage>
#include <QRect>
#include <QString>

/*
 * Captures a long scrolling area (web page, document, chat...). It finds the selected area on screen,
 * scrolls it with the mouse wheel, takes a picture after every step and joins the pictures by
 * matching the rows that overlap. Parts that stay fixed while scrolling (headers, footers) are kept once.
 * Press Esc to stop early.
 */
class WinScrollCapture : public QThread
{
	Q_OBJECT
public:
	explicit WinScrollCapture(const QImage &firstFrame, QObject *parent = nullptr);

signals:
	// message is empty when everything went fine
	void finished(const QImage &result, const QString &message);

protected:
	void run() override;

private:
	QImage mFirstFrame;
};

#endif //KSNIP_WINSCROLLCAPTURE_H
