/*
 * Copyright (C) 2017 Damir Porobic <https://github.com/damirporobic>
 *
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

#if  defined(_WIN32) && defined(QT_NO_DEBUG)
// Prevent starting console in background under windows
#pragma comment(linker, "/SUBSYSTEM:windows /ENTRY:mainCRTStartup")
#endif

#include "src/gui/theme/ModernTheme.h"
#include <QDir>
#include <QSettings>
#include "BuildConfig.h"
#include "src/bootstrapper/BootstrapperFactory.h"
#include "src/logging/LogOutputHandler.h"

int main(int argc, char** argv)
{
	qInstallMessageHandler(LogOutputHandler::handleOutput);

	QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);

    QApplication app(argc, argv);
    app.setAttribute(Qt::AA_UseHighDpiPixmaps);

    app.setOrganizationName(QLatin1String("ksnip"));
    app.setOrganizationDomain(QLatin1String("ksnip.ksnip.org"));
    app.setApplicationName(QLatin1String("ksnip"));
    app.setApplicationVersion(QLatin1String(KSNIP_VERSION));
    app.setDesktopFileName(QLatin1String("org.ksnip.ksnip.desktop"));

    // Portable mode: a file called portable.txt next to ksnip.exe keeps all settings in the "data" folder next to it
    auto appFolder = QDir(QCoreApplication::applicationDirPath());
    if (appFolder.exists(QLatin1String("portable.txt"))) {
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, appFolder.filePath(QLatin1String("data")));
    }

    auto dependencyInjector = new DependencyInjector;
	DependencyInjectorBootstrapper::BootstrapCore(dependencyInjector);

	ModernTheme::apply(app, dependencyInjector->get<IConfig>()->applicationStyle());

	BootstrapperFactory bootstrapperFactory;
	return bootstrapperFactory.create(dependencyInjector)->start(app);
}


