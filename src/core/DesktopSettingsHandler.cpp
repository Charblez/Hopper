#include "DesktopSettingsHandler.h"

#include <QApplication>
#include <QDir>
#include <QMenu>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QWindow>

DesktopSettingsHandler::DesktopSettingsHandler(QObject* parent) : QObject(parent) {}
DesktopSettingsHandler::~DesktopSettingsHandler()
{
    if(m_tray) m_tray->hide();
    delete m_menu;
}

void DesktopSettingsHandler::attachWindow(QWindow* window)
{
    m_window = window;
    if(m_tray || !qobject_cast<QApplication*>(QCoreApplication::instance())) return;
    QIcon trayIcon(QStringLiteral(":/qt/qml/Hopper/rsc/icons/hopper.png"));
    if(trayIcon.isNull()) trayIcon = QApplication::windowIcon();
    m_tray = new QSystemTrayIcon(trayIcon, this);
    m_tray->setToolTip(tr("Hopper Server Manager"));
    m_menu = new QMenu;
    auto restore = [this]() {
        if(!m_window) return;
        if(m_window->windowStates() & Qt::WindowMinimized)
            m_window->showNormal();
        else
            m_window->show();
        m_window->raise();
        m_window->requestActivate();
        m_tray->hide();
    };
    m_menu->addAction(tr("Open Hopper"), this, restore);
    m_menu->addSeparator();
    m_menu->addAction(tr("Quit Hopper"), this, [this]() {
        m_quitting = true;
        if(m_tray) m_tray->hide();
        QCoreApplication::quit();
    });
    m_tray->setContextMenu(m_menu);
    connect(m_tray, &QSystemTrayIcon::activated, this,
            [restore](QSystemTrayIcon::ActivationReason reason) {
        if(reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) restore();
    });
}

bool DesktopSettingsHandler::hideToTray()
{
    if(m_quitting || !m_window || !m_tray || !QSystemTrayIcon::isSystemTrayAvailable()) return false;
    m_tray->show();
    m_window->hide();
    return true;
}

bool DesktopSettingsHandler::startupSupported()
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

bool DesktopSettingsHandler::setLaunchOnLogin(bool enabled)
{
#ifdef Q_OS_WIN
    QSettings startup(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                      QSettings::NativeFormat);
    if(enabled)
        startup.setValue("Hopper", '"' + QDir::toNativeSeparators(QCoreApplication::applicationFilePath()) + '"');
    else
        startup.remove("Hopper");
    startup.sync();
    return startup.status() == QSettings::NoError;
#else
    return !enabled;
#endif
}
