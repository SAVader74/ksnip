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

#ifndef KSNIP_WINTEXTRECOGNIZER_H
#define KSNIP_WINTEXTRECOGNIZER_H

#include <QThread>
#include <QImage>
#include <QString>

/*
 * Reads the text out of an image using the OCR that is built into Windows 10
 * and 11, so nothing extra needs to be installed. Runs in its own thread.
 */
class WinTextRecognizer : public QThread
{
	Q_OBJECT
public:
	explicit WinTextRecognizer(const QImage &image, QObject *parent = nullptr);

signals:
	// error is empty on success
	void recognized(const QString &text, const QString &language, const QString &error);

protected:
	void run() override;

private:
	QImage mImage;
};

#endif //KSNIP_WINTEXTRECOGNIZER_H
