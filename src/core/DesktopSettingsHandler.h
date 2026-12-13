#pragma once

#include <QObject>
#include <QPointer>

class QWindow;
class QSystemTrayIcon;
class QMenu;

// Native desktop integration is owned by SettingsManager, on the UI thread.
class DesktopSettingsHandler : public QObject
{
    Q_OBJECT
public:
    explicit DesktopSettingsHandler(QObject* parent);
    ~DesktopSettingsHandler() override;
    void attachWindow(QWindow* window);
    bool hideToTray();
    static bool startupSupported();
    static bool setLaunchOnLogin(bool enabled);
private:
    QPointer<QWindow> m_window;
    QSystemTrayIcon* m_tray = nullptr;
    QMenu* m_menu = nullptr;
    bool m_quitting = false;
};
