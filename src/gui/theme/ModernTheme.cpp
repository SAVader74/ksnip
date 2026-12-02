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

#include "ModernTheme.h"

#include <QPalette>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QSettings>
#include <QStyleFactory>
#include <QFont>

namespace {
const QString Auto = QStringLiteral("Modern Auto");
const QString Light = QStringLiteral("Modern Light");
const QString Dark = QStringLiteral("Modern Dark");
}

QStringList ModernTheme::styleNames()
{
	return { Auto, Light, Dark };
}

bool ModernTheme::isModernStyle(const QString &name)
{
	return styleNames().contains(name);
}

bool ModernTheme::systemUsesDarkMode()
{
#ifdef _WIN32
	QSettings settings(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"), QSettings::NativeFormat);
	return settings.value(QStringLiteral("AppsUseLightTheme"), 1).toInt() == 0;
#else
	return false;
#endif
}

bool ModernTheme::isDark(const QString &styleName)
{
	return styleName == Dark || (styleName == Auto && systemUsesDarkMode());
}

QString ModernTheme::nameForDark(bool dark)
{
	return dark ? Dark : Light;
}

QIcon ModernTheme::modeIcon(bool currentlyDark, const QColor &color)
{
	const int size = 64;
	QPixmap pixmap(size, size);
	pixmap.fill(Qt::transparent);

	QPainter painter(&pixmap);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Qt::NoPen);
	painter.setBrush(color);

	if (currentlyDark) {
		// Sun: disc with rays
		painter.drawEllipse(QPointF(32, 32), 11, 11);
		painter.setPen(QPen(color, 4.5, Qt::SolidLine, Qt::RoundCap));
		for (int i = 0; i < 8; ++i) {
			painter.save();
			painter.translate(32, 32);
			painter.rotate(i * 45);
			painter.drawLine(QPointF(0, -19), QPointF(0, -26));
			painter.restore();
		}
	} else {
		// Moon: crescent
		QPainterPath moon;
		moon.addEllipse(QPointF(30, 32), 20, 20);
		QPainterPath cut;
		cut.addEllipse(QPointF(40, 26), 17, 17);
		painter.drawPath(moon.subtracted(cut));
	}

	painter.end();
	return QIcon(pixmap);
}

void ModernTheme::apply(QApplication &app, const QString &styleName)
{
	if (!isModernStyle(styleName)) {
		app.setStyle(styleName);
		return;
	}

	auto dark = isDark(styleName);

	app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
	app.setPalette(palette(dark));

	auto font = app.font();
	font.setFamily(QStringLiteral("Segoe UI"));
	font.setPointSize(10);
	app.setFont(font);

	app.setStyleSheet(styleSheet(dark));
}

QPalette ModernTheme::palette(bool dark)
{
	QColor window, base, alt, text, disabledText, button, highlight, border;
	if (dark) {
		window = QColor(0x1e, 0x1f, 0x24);
		base = QColor(0x16, 0x17, 0x1b);
		alt = QColor(0x26, 0x28, 0x2e);
		text = QColor(0xe8, 0xea, 0xee);
		disabledText = QColor(0x7b, 0x7f, 0x89);
		button = QColor(0x2b, 0x2d, 0x34);
		highlight = QColor(0x5b, 0x8c, 0xff);
	} else {
		window = QColor(0xf4, 0xf5, 0xf8);
		base = QColor(0xff, 0xff, 0xff);
		alt = QColor(0xec, 0xee, 0xf3);
		text = QColor(0x1c, 0x1e, 0x24);
		disabledText = QColor(0x9a, 0x9e, 0xa8);
		button = QColor(0xff, 0xff, 0xff);
		highlight = QColor(0x2f, 0x6b, 0xff);
	}

	QPalette p;
	p.setColor(QPalette::Window, window);
	p.setColor(QPalette::WindowText, text);
	p.setColor(QPalette::Base, base);
	p.setColor(QPalette::AlternateBase, alt);
	p.setColor(QPalette::ToolTipBase, base);
	p.setColor(QPalette::ToolTipText, text);
	p.setColor(QPalette::Text, text);
	p.setColor(QPalette::Button, button);
	p.setColor(QPalette::ButtonText, text);
	p.setColor(QPalette::BrightText, Qt::red);
	p.setColor(QPalette::Link, highlight);
	p.setColor(QPalette::Highlight, highlight);
	p.setColor(QPalette::HighlightedText, Qt::white);
	p.setColor(QPalette::PlaceholderText, disabledText);
	p.setColor(QPalette::Disabled, QPalette::Text, disabledText);
	p.setColor(QPalette::Disabled, QPalette::WindowText, disabledText);
	p.setColor(QPalette::Disabled, QPalette::ButtonText, disabledText);
	return p;
}

QString ModernTheme::styleSheet(bool dark)
{
	// Only shape and spacing here, colours come from the palette so icons keep matching.
	const auto hover = dark ? QStringLiteral("rgba(255,255,255,26)") : QStringLiteral("rgba(0,0,0,18)");
	const auto pressed = dark ? QStringLiteral("rgba(255,255,255,46)") : QStringLiteral("rgba(0,0,0,34)");
	const auto line = dark ? QStringLiteral("#3a3d46") : QStringLiteral("#d6d9e0");
	const auto accent = dark ? QStringLiteral("#5b8cff") : QStringLiteral("#2f6bff");

	return QString::fromUtf8(R"(
QToolBar { border: 0px; spacing: 4px; padding: 4px; }
QToolBar QToolButton:hover { background-color: %1; border-radius: 6px; }
QToolBar QToolButton:pressed, QToolBar QToolButton:checked { background-color: %2; border-radius: 6px; }

QPushButton { border: 1px solid %3; border-radius: 8px; padding: 6px 14px; }
QPushButton:hover { border-color: %4; }
QPushButton:default { border-color: %4; }
QPushButton:pressed { background: %2; }

QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit {
	border: 1px solid %3; border-radius: 7px; padding: 4px 8px;
}
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus { border-color: %4; }
QComboBox::drop-down { border: 0px; width: 22px; }

QMenuBar { padding: 2px; background-color: palette(window); color: palette(window-text); }
QMenuBar::item { padding: 5px 10px; border-radius: 6px; background: transparent; }
QMenuBar::item:selected { background: %1; }
QMenu { background-color: palette(window); color: palette(window-text); border: 1px solid %3; border-radius: 10px; padding: 6px; }
QMenu::item { padding: 6px 24px 6px 12px; border-radius: 6px; }
QMenu::item:selected { background: %4; color: white; }
QMenu::separator { height: 1px; background: %3; margin: 5px 8px; }

QTabBar::tab { padding: 6px 14px; border-top-left-radius: 8px; border-top-right-radius: 8px; }
QTabBar::close-button { image: url(:/icons/%6/tabclose.svg); subcontrol-position: right; border-radius: 4px; padding: 2px; }
QTabBar::close-button:hover { background-color: %1; }
QGroupBox { border: 1px solid %3; border-radius: 10px; margin-top: 10px; padding-top: 8px; }
QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; }

QScrollBar:vertical { width: 10px; background: transparent; margin: 0; }
QScrollBar::handle:vertical { background: %5; border-radius: 5px; min-height: 30px; }
QScrollBar:horizontal { height: 10px; background: transparent; margin: 0; }
QScrollBar::handle:horizontal { background: %5; border-radius: 5px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QToolTip { background-color: palette(base); color: palette(text); border: 1px solid %3; border-radius: 6px; padding: 4px 8px; }
)").arg(hover, pressed, line, accent, dark ? QStringLiteral("#4a4e59") : QStringLiteral("#bfc3cc"), dark ? QStringLiteral("dark") : QStringLiteral("light"));
}
