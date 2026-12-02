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
struct OcrPreparation
{
	double scale = 0;          // 0 = choose automatically from the image size
	bool grayscale = false;
	bool autoInvert = false;   // turn light-on-dark text into dark-on-light
	bool sharpen = false;
};

class WinTextRecognizer : public QThread
{
	Q_OBJECT
public:
	static QImage prepare(const QImage &image, const OcrPreparation &options);
	// Blocks, so never call it from the GUI thread
	// Reads the image several different ways at the same time and keeps the answer the others agree with most
	static QString recognizeBest(const QImage &image, QString &language, QString &error);
	static QString recognizeBlocking(const QImage &image, const OcrPreparation &options, QString &language, QString &error);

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
