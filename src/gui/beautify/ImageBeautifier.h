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

#ifndef KSNIP_IMAGEBEAUTIFIER_H
#define KSNIP_IMAGEBEAUTIFIER_H

#include <QImage>
#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>

struct BeautifyPreset
{
	QString name;
	QColor from;
	QColor to;
	bool transparent;
	int kind = 0;   // 0 gradient, 1 transparent, 2 blurred copy of the screenshot, 3 darker blurred copy, 4 wallpaper, 5 blurred wallpaper, 6 own picture, 7 plain colour
};

struct BeautifyOptions
{
	int preset = 0;
	int padding = 64;
	int cornerRadius = 12;
	int shadow = 30;
	int ratio = 0;   // index into ImageBeautifier::ratioNames(), 0 = as needed
	int inset = 0;   // frame around the screenshot, drawn inside the shadow
	bool autoBalance = false;   // frame takes the colour of the screenshot edges
	QImage background;   // used by the wallpaper and own picture backgrounds
};

/*
 * Puts a screenshot on a nice gradient background with rounded corners and a
 * soft shadow, like the "background" tool in popular Mac screenshot apps.
 */
class ImageBeautifier
{
public:
	static QList<BeautifyPreset> presets();
	static QStringList ratioNames();
	static QImage apply(const QImage &image, const BeautifyOptions &options);
};

#endif //KSNIP_IMAGEBEAUTIFIER_H
