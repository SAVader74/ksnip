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

#ifndef KSNIP_BEAUTIFYDIALOG_H
#define KSNIP_BEAUTIFYDIALOG_H

#include <QDialog>
#include <QImage>

#include "ImageBeautifier.h"

class QComboBox;
class QLabel;
class QSlider;

class BeautifyDialog : public QDialog
{
	Q_OBJECT
public:
	explicit BeautifyDialog(const QImage &image, QWidget *parent = nullptr);
	QImage result() const;

private:
	QImage mImage;
	QComboBox *mPresetCombo;
	QSlider *mPaddingSlider;
	QSlider *mRadiusSlider;
	QSlider *mShadowSlider;
	QLabel *mPreview;

	BeautifyOptions options() const;
	void updatePreview();
	void saveOptions() const;
};

#endif //KSNIP_BEAUTIFYDIALOG_H
