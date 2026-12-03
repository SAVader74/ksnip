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


#ifndef KSNIP_REMOVEBACKGROUNDDIALOG_H
#define KSNIP_REMOVEBACKGROUNDDIALOG_H

#include <QDialog>
#include <QImage>
#include <QColor>

class QLabel;
class QSlider;
class QCheckBox;

// Makes the background of a picture transparent (for a transparent PNG).
// Works from a colour: by default the colour along the edges of the picture, or any colour you click.
class RemoveBackgroundDialog : public QDialog
{
	Q_OBJECT
public:
	explicit RemoveBackgroundDialog(const QImage &image, QWidget *parent = nullptr);
	QImage result() const;

	static QColor edgeColor(const QImage &image);
	static QImage removeBackground(const QImage &image, const QColor &color, int tolerance, bool onlyFromEdges, const QPoint &seed = QPoint(-1, -1));

protected:
	bool eventFilter(QObject *watched, QEvent *event) override;
	void resizeEvent(QResizeEvent *event) override;

private:
	QImage mImage;
	QImage mResult;
	QColor mColor;
	QPoint mSeed;
	QLabel *mPreview;
	QLabel *mColorLabel;
	QSlider *mToleranceSlider;
	QCheckBox *mEdgesOnlyCheck;

	void update();
	QPixmap checkerPreview(const QImage &image) const;
	void pickColorAt(const QPoint &labelPos);
};

#endif //KSNIP_REMOVEBACKGROUNDDIALOG_H
