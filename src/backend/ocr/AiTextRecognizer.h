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

#ifndef KSNIP_AITEXTRECOGNIZER_H
#define KSNIP_AITEXTRECOGNIZER_H

#include <QImage>
#include <QString>

/*
 * Offline AI text reader (PaddleOCR models run with ONNX Runtime). Everything happens on this computer.
 * The model files are looked for in the "models" folder next to the program.
 * Blocks while working, so never call it from the GUI thread.
 */
class AiTextRecognizer
{
public:
	static bool isAvailable();
	// Returns false when the models are missing or something went wrong, error then explains what
	static bool recognize(const QImage &image, QString &text, QString &error);
};

#endif //KSNIP_AITEXTRECOGNIZER_H
