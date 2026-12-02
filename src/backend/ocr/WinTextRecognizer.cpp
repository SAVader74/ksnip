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

// WinRT headers first, they do not like to be included after Qt's macros
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Storage.Streams.h>

#include "WinTextRecognizer.h"

using namespace winrt;
using namespace winrt::Windows::Graphics::Imaging;
using namespace winrt::Windows::Media::Ocr;
using namespace winrt::Windows::Storage::Streams;

WinTextRecognizer::WinTextRecognizer(const QImage &image, QObject *parent) :
	QThread(parent),
	mImage(image)
{
}

void WinTextRecognizer::run()
{
	QString text;
	QString language;
	QString error;

	try {
		init_apartment(apartment_type::multi_threaded);

		auto engine = OcrEngine::TryCreateFromUserProfileLanguages();
		if (!engine) {
			error = tr("Windows has no text recognition language installed. In Windows Settings go to Time & language, "
					   "Language & region, add a language and tick \"Optical character recognition\".");
		} else {
			language = QString::fromStdWString(engine.RecognizerLanguage().DisplayName().c_str());

			// Small text is read much better when enlarged, huge images must be reduced
			auto image = mImage.convertToFormat(QImage::Format_ARGB32_Premultiplied);
			auto maxSize = static_cast<int>(OcrEngine::MaxImageDimension());
			if (qMax(image.width(), image.height()) < 1200) {
				image = image.scaled(image.size() * 2, Qt::KeepAspectRatio, Qt::SmoothTransformation);
			}
			if (qMax(image.width(), image.height()) > maxSize) {
				image = image.scaled(maxSize, maxSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
			}

			DataWriter writer;
			writer.WriteBytes(array_view<uint8_t const>(image.constBits(), image.constBits() + image.sizeInBytes()));
			auto buffer = writer.DetachBuffer();
			auto bitmap = SoftwareBitmap::CreateCopyFromBuffer(buffer, BitmapPixelFormat::Bgra8, image.width(), image.height(), BitmapAlphaMode::Premultiplied);

			auto result = engine.RecognizeAsync(bitmap).get();
			QStringList lines;
			for (auto const &line : result.Lines()) {
				lines << QString::fromStdWString(line.Text().c_str());
			}
			text = lines.join(QLatin1Char('\n'));
		}
	} catch (hresult_error const &e) {
		error = tr("Text recognition failed: %1").arg(QString::fromStdWString(e.message().c_str()));
	} catch (...) {
		error = tr("Text recognition failed.");
	}

	emit recognized(text, language, error);
}
