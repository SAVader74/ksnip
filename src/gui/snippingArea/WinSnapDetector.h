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

#ifndef KSNIP_WINSNAPDETECTOR_H
#define KSNIP_WINSNAPDETECTOR_H

#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QPoint>
#include <QRect>

/*
 * Finds the "box" (window, panel, button, picture...) that is under a screen
 * position, so the snipping area can snap to it. All coordinates are physical
 * screen pixels as used by the Windows API.
 *
 * The lookup runs in its own thread because asking other applications about
 * their UI can be slow. Only the newest request is processed.
 */
class WinSnapDetector : public QThread
{
	Q_OBJECT
public:
	explicit WinSnapDetector(QObject *parent = nullptr);
	~WinSnapDetector() override;

	void request(const QPoint &physicalPos);

signals:
	// Empty rect means nothing was found
	void detected(const QPoint &physicalPos, const QRect &physicalRect);

protected:
	void run() override;

private:
	QMutex mMutex;
	QWaitCondition mCondition;
	QPoint mPendingPos;
	bool mHasPending;
	bool mStop;
};

#endif //KSNIP_WINSNAPDETECTOR_H
