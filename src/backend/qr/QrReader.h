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


#ifndef KSNIP_QRREADER_H
#define KSNIP_QRREADER_H

#include <QImage>
#include <QList>
#include <QString>

struct QrResult
{
	QString text;
	QString format;
};

// Finds QR codes (and other common barcodes) in a picture, completely offline
class QrReader
{
public:
	static bool isAvailable();
	static QList<QrResult> read(const QImage &image);
};

#endif //KSNIP_QRREADER_H
