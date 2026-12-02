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

#ifndef KSNIP_MODERNTHEME_H
#define KSNIP_MODERNTHEME_H

#include <QApplication>
#include <QStringList>
#include <QIcon>
#include <QColor>

/*
 * A softer, rounder look for the whole application. Three variants:
 * "Modern Auto" follows the Windows light/dark setting, "Modern Light" and
 * "Modern Dark" force one. Any other style name falls back to a plain Qt style.
 */
class ModernTheme
{
public:
	static QStringList styleNames();
	static bool isModernStyle(const QString &name);
	static void apply(QApplication &app, const QString &styleName);
	// True when the given style name ends up dark (Auto follows Windows)
	static bool isDark(const QString &styleName);
	static QString nameForDark(bool dark);
	// Sun when the app is dark (click to go light), moon when light (click to go dark)
	static QIcon modeIcon(bool currentlyDark, const QColor &color);

private:
	static bool systemUsesDarkMode();
	static QPalette palette(bool dark);
	static QString styleSheet(bool dark);
};

#endif //KSNIP_MODERNTHEME_H
