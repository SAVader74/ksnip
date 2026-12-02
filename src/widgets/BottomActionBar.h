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

#ifndef KSNIP_BOTTOMACTIONBAR_H
#define KSNIP_BOTTOMACTIONBAR_H

#include <QWidget>
#include <QImage>
#include <QIcon>
#include <functional>

class QToolButton;

/*
 * Slim bar below the editor with the quick actions (copy, pin, save, upload) and a
 * "Drag me" handle that drags the picture straight into another application.
 */
class BottomActionBar : public QWidget
{
	Q_OBJECT
public:
	BottomActionBar(const QIcon &copyIcon, const QIcon &pinIcon, const QIcon &saveIcon, const QIcon &uploadIcon, QWidget *parent = nullptr);
	void setImageProvider(const std::function<QImage()> &provider);

signals:
	void copyRequested();
	void pinRequested();
	void saveRequested();
	void uploadRequested();

private:
	QToolButton *mDragButton;
	std::function<QImage()> mImageProvider;
	QPoint mPressPos;

	bool eventFilter(QObject *watched, QEvent *event) override;
	void startDrag();
};

#endif //KSNIP_BOTTOMACTIONBAR_H
