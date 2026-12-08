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


#ifndef KSNIP_COMBINEDIALOG_H
#define KSNIP_COMBINEDIALOG_H

#include <QDialog>
#include <QImage>
#include <QList>

class QLabel;
class QListWidget;
class QComboBox;
class QSpinBox;
class QCheckBox;
class QPushButton;

// Joins several screenshots into one picture: side by side, one under the other, or in a grid.
class CombineDialog : public QDialog
{
	Q_OBJECT
public:
	enum Layout { SideBySide, Stacked, Grid };

	explicit CombineDialog(const QImage &current, QWidget *parent = nullptr);
	QImage result() const;

	static QImage combine(const QList<QImage> &images, Layout layout, int gap, const QColor &background, bool sameSize);

private:
	QList<QImage> mImages;
	QImage mResult;
	QLabel *mPreview;
	QListWidget *mList;
	QComboBox *mLayoutCombo;
	QComboBox *mBackgroundCombo;
	QSpinBox *mGapSpin;
	QCheckBox *mSameSizeCheck;
	QPushButton *mOkButton;

	void addFiles();
	void addImage(const QImage &image, const QString &name);
	void moveSelected(int delta);
	void removeSelected();
	void refresh();
	QColor background() const;
};

#endif //KSNIP_COMBINEDIALOG_H
