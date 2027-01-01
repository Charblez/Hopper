//---------------------------------------------------------------------------
// Filename: DesktopSettingsHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "DesktopSettingsHandler.h"
//---------------------------------------------------------------------------

#include <QApplication>
#include <QDir>
#include <QMenu>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QWindow>

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
DesktopSettingsHandler::DesktopSettingsHandler(QObject* argp_parent)
    : QObject(argp_parent) {}

DesktopSettingsHandler::~DesktopSettingsHandler()
{
    if(mp_tray) mp_tray->hide();
    delete mp_menu;
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void DesktopSettingsHandler::attachWindow(QWindow* argp_window)
{
    mp_window = argp_window;
    if(mp_tray || !qobject_cast<QApplication*>(QCoreApplication::instance())) return;
    QIcon trayIcon(QStringLiteral(":/qt/qml/Hopper/rsc/icons/hopper.png"));
    if(trayIcon.isNull()) trayIcon = QApplication::windowIcon();
    mp_tray = new QSystemTrayIcon(trayIcon, this);
    mp_tray->setToolTip(tr("Hopper Server Manager"));
    mp_menu = new QMenu;
    mp_menu->addAction(tr("Open Hopper"), this, &DesktopSettingsHandler::mf_restoreWindow);
    mp_menu->addSeparator();
    mp_menu->addAction(tr("Quit Hopper"), this, [this]() {
        m_quitting = true;
        if(mp_window && mp_window->property("hasUnsavedEdits").toBool())
        {
            //The window asks what to do with them, and closes itself after
            mf_restoreWindow();
            mp_window->close();
            m_quitting = false;
            return;
        }
        if(mp_tray) mp_tray->hide();
        QCoreApplication::quit();
    });
    mp_tray->setContextMenu(mp_menu);
    connect(mp_tray, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason arg_reason) {
        if(arg_reason == QSystemTrayIcon::Trigger || arg_reason == QSystemTrayIcon::DoubleClick)
            mf_restoreWindow();
    });
}

bool DesktopSettingsHandler::hideToTray()
{
    if(m_quitting || !mp_window || !mp_tray || !QSystemTrayIcon::isSystemTrayAvailable()) return false;
    mp_tray->show();
    mp_window->hide();
    return true;
}

void DesktopSettingsHandler::hideWhilePlaying()
{
    if(mp_window && mp_window->isVisible()) m_hiddenForPlaying = hideToTray();
}

void DesktopSettingsHandler::showAfterPlaying()
{
    if(m_hiddenForPlaying) mf_restoreWindow();
}

bool DesktopSettingsHandler::startupSupported()
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

bool DesktopSettingsHandler::setLaunchOnLogin(bool arg_enabled)
{
#ifdef Q_OS_WIN
    QSettings startup(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                      QSettings::NativeFormat);
    if(arg_enabled)
        startup.setValue("Hopper", '"' + QDir::toNativeSeparators(QCoreApplication::applicationFilePath()) + '"');
    else
        startup.remove("Hopper");
    startup.sync();
    return startup.status() == QSettings::NoError;
#else
    return !arg_enabled;
#endif
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void DesktopSettingsHandler::mf_restoreWindow()
{
    m_hiddenForPlaying = false;
    if(!mp_window) return;
    if(mp_window->windowStates() & Qt::WindowMinimized)
        mp_window->showNormal();
    else
        mp_window->show();
    mp_window->raise();
    mp_window->requestActivate();
    mp_tray->hide();
}
