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
#include <QEvent>
#include <QWidget>
#include <QToolButton>
#include <QToolTip>
#include <QAction>
#include <QHelpEvent>
#include <QKeySequence>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>
#endif

namespace {

// Makes the Windows title bar match the app (dark or light) instead of staying white
class ChromeFilter : public QObject
{
public:
	ChromeFilter(bool dark, const QColor &caption, const QColor &text) : QObject(nullptr), mDark(dark), mCaption(caption), mText(text) {}

protected:
	bool eventFilter(QObject *watched, QEvent *event) override
	{
#ifdef _WIN32
		if (event->type() == QEvent::Show && watched->isWidgetType()) {
			auto widget = static_cast<QWidget *>(watched);
			if (widget->isWindow()) {
				auto hwnd = reinterpret_cast<HWND>(widget->winId());
				BOOL dark = mDark ? TRUE : FALSE;
				DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));   // dark title bar buttons and text
				COLORREF caption = RGB(mCaption.red(), mCaption.green(), mCaption.blue());
				COLORREF text = RGB(mText.red(), mText.green(), mText.blue());
				DwmSetWindowAttribute(hwnd, 35, &caption, sizeof(caption));   // title bar colour (Windows 11)
				DwmSetWindowAttribute(hwnd, 34, &caption, sizeof(caption));   // border colour
				DwmSetWindowAttribute(hwnd, 36, &text, sizeof(text));         // title text colour
			}
		}
#else
		Q_UNUSED(watched) Q_UNUSED(event)
#endif
		return false;
	}

private:
	bool mDark;
	QColor mCaption;
	QColor mText;
};

// Adds the keyboard shortcut to the hover tip of tool buttons, e.g. "Crop Screen Capture (Shift+C)"
class ShortcutTipFilter : public QObject
{
protected:
	bool eventFilter(QObject *watched, QEvent *event) override
	{
		if (event->type() != QEvent::ToolTip) {
			return false;
		}
		auto button = qobject_cast<QToolButton *>(watched);
		if (button == nullptr || button->defaultAction() == nullptr) {
			return false;
		}
		auto sequence = button->defaultAction()->shortcut();
		if (sequence.isEmpty() || sequence == QKeySequence(Qt::Key_Undo) || sequence == QKeySequence(Qt::Key_Redo)) {
			return false;
		}
		auto tip = button->toolTip();
		auto keys = sequence.toString(QKeySequence::NativeText);
		if (tip.isEmpty() || keys.isEmpty() || tip.contains(keys, Qt::CaseInsensitive) || tip.contains(QLatin1String("Shift+"), Qt::CaseInsensitive) || tip.contains(QLatin1String("Ctrl+"), Qt::CaseInsensitive)) {
			return false;
		}
		auto helpEvent = static_cast<QHelpEvent *>(event);
		QToolTip::showText(helpEvent->globalPos(), tip + QStringLiteral("  (") + keys + QLatin1Char(')'), button);
		return true;
	}
};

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
	static ShortcutTipFilter *tipFilter = nullptr;
	if (tipFilter == nullptr) {
		tipFilter = new ShortcutTipFilter;
		app.installEventFilter(tipFilter);
	}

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

	static ChromeFilter *filter = nullptr;
	if (filter != nullptr) {
		app.removeEventFilter(filter);
		delete filter;
	}
	auto p = palette(dark);
	filter = new ChromeFilter(dark, p.color(QPalette::Window), p.color(QPalette::WindowText));
	app.installEventFilter(filter);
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
	// Only shape and spacing here, base colours come from the palette so icons keep matching.
	const auto hover = dark ? QStringLiteral("rgba(255,255,255,22)") : QStringLiteral("rgba(0,0,0,16)");
	const auto pressed = dark ? QStringLiteral("rgba(255,255,255,40)") : QStringLiteral("rgba(0,0,0,30)");
	const auto line = dark ? QStringLiteral("#34363f") : QStringLiteral("#d9dce4");
	const auto accent = dark ? QStringLiteral("#5b8cff") : QStringLiteral("#2f6bff");
	const auto handle = dark ? QStringLiteral("#4a4e59") : QStringLiteral("#bfc3cc");
	const auto panel = dark ? QStringLiteral("#25272d") : QStringLiteral("#ffffff");
	const auto field = dark ? QStringLiteral("#1a1b20") : QStringLiteral("#eef0f5");
	const auto folder = dark ? QStringLiteral("dark") : QStringLiteral("light");

	return QString::fromUtf8(R"(
/* Top toolbar: icons sit in soft rounded buttons, no frames */
QToolBar { border: 0px; spacing: 2px; padding: 6px 8px; background: palette(window); }
QToolBar::handle { image: none; width: 0px; height: 0px; }
QToolBar::separator { width: 1px; background: %3; margin: 6px 8px; }
QToolBar QToolButton { border: 0px; border-radius: 9px; padding: 7px 10px; margin: 0px 1px; }
QToolBar QToolButton:hover { background-color: %1; }
QToolBar QToolButton:pressed, QToolBar QToolButton:checked { background-color: %2; }
QToolBar QToolButton:disabled { background: transparent; }
QToolBar QToolButton::menu-button { border: 0px; width: 14px; border-top-right-radius: 9px; border-bottom-right-radius: 9px; }
QToolBar QToolButton::menu-button:hover { background-color: %1; }

QPushButton { border: 1px solid %3; border-radius: 9px; padding: 7px 16px; background: %7; }
QPushButton:hover { border-color: %4; }
QPushButton:default { background: %4; border-color: %4; color: white; }
QPushButton:pressed { background: %2; }
QPushButton:disabled { color: palette(mid); background: transparent; }

QLineEdit, QPlainTextEdit, QTextEdit { border: 1px solid %3; border-radius: 8px; padding: 6px 10px; background: %8; selection-background-color: %4; }
QSpinBox, QDoubleSpinBox { border: 1px solid %3; border-radius: 8px; padding: 5px 8px; background: %8; selection-background-color: %4; }
QSpinBox::up-button, QSpinBox::down-button, QDoubleSpinBox::up-button, QDoubleSpinBox::down-button { width: 0px; border: 0px; }
QComboBox { border: 1px solid %3; border-radius: 8px; padding: 5px 10px; background: %8; }
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus { border-color: %4; }
QComboBox::drop-down { border: 0px; width: 24px; }
QComboBox QAbstractItemView { background: %7; border: 1px solid %3; border-radius: 8px; padding: 4px; selection-background-color: %4; outline: 0; }

QCheckBox, QRadioButton { spacing: 8px; }
QSlider::groove:horizontal { height: 4px; background: %3; border-radius: 2px; }
QSlider::sub-page:horizontal { background: %4; border-radius: 2px; }
QSlider::handle:horizontal { background: white; border: 1px solid %9; width: 16px; height: 16px; margin: -7px 0; border-radius: 9px; }

QMenuBar { padding: 2px 6px; background-color: palette(window); color: palette(window-text); }
QMenuBar::item { padding: 5px 10px; border-radius: 7px; background: transparent; }
QMenuBar::item:selected { background: %1; }
QMenu { background-color: %7; color: palette(window-text); border: 1px solid %3; border-radius: 12px; padding: 6px; }
/* Menu items keep the default layout so labels and shortcuts stay spaced correctly */

QTabBar::tab { padding: 7px 16px; border-top-left-radius: 9px; border-top-right-radius: 9px; margin-right: 2px; }
QTabBar::tab:selected { background: %7; }
QTabBar::close-button { image: url(:/icons/%6/tabclose.svg); subcontrol-position: right; border-radius: 5px; padding: 2px; }
QTabBar::close-button:hover { background-color: %1; }
QTabWidget::pane { border: 0px; }
QGroupBox { border: 1px solid %3; border-radius: 12px; margin-top: 12px; padding-top: 10px; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
QDialog { background: palette(window); }
QDockWidget { border: 0px; }
QSplitter::handle { background: transparent; }

QScrollBar:vertical { width: 10px; background: transparent; margin: 0; }
QScrollBar::handle:vertical { background: %5; border-radius: 5px; min-height: 30px; }
QScrollBar:horizontal { height: 10px; background: transparent; margin: 0; }
QScrollBar::handle:horizontal { background: %5; border-radius: 5px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QStatusBar { background: palette(window); border-top: 1px solid %3; }
QStatusBar::item { border: 0px; }
QToolButton[barButton="true"] { border: 0px; border-radius: 9px; padding: 6px 12px; }
QToolButton[barButton="true"]:hover { background-color: %1; }
QToolButton[barButton="true"]:pressed { background-color: %2; }
QToolButton[barButton="true"]:disabled { background: transparent; }
QToolButton[dragPill="true"] { border: 1px dashed %4; border-radius: 15px; padding: 6px 34px; color: %4; font-weight: 600; }
QToolButton[dragPill="true"]:hover { background-color: %1; }
QToolButton[dragPill="true"]:disabled { border-color: %3; color: palette(mid); }
kImageAnnotator--CustomToolButton:hover { background-color: %1; border-radius: 10px; }
kImageAnnotator--CustomToolButton:checked { background-color: %2; border-radius: 10px; }
kImageAnnotator--CustomToolButton::menu-button { border: 0px; width: 12px; subcontrol-origin: padding; subcontrol-position: bottom right; }
kImageAnnotator--CustomToolButton::menu-arrow { image: url(%10); width: 10px; height: 10px; }

QToolTip { background-color: %7; color: palette(text); border: 1px solid %3; border-radius: 8px; padding: 5px 9px; }
)").arg(hover, pressed, line, accent, handle, folder, panel, field, dark ? QStringLiteral("#8a8f9c") : QStringLiteral("#b7bcc8"), dark ? QStringLiteral(":/icons/menuArrowDark.svg") : QStringLiteral(":/icons/menuArrowLight.svg"));
}
