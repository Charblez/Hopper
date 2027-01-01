//---------------------------------------------------------------------------
// Filename: DesktopSettingsHandler.h
// Author: Charles Bassani
// Description: Tray icon and launch on login. Owned by SettingsManager, on
//              the UI thread.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QWindow>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QSystemTrayIcon;
class QMenu;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class DesktopSettingsHandler : public QObject
{
    Q_OBJECT

public:
    explicit DesktopSettingsHandler(QObject* argp_parent);
    ~DesktopSettingsHandler() override;

    void attachWindow(QWindow* argp_window);
    bool hideToTray();

    //Showing only undoes the hiding, never what the user hid before playing
    void hideWhilePlaying();
    void showAfterPlaying();

    static bool startupSupported();
    static bool setLaunchOnLogin(bool arg_enabled);

private:
    void mf_restoreWindow();

    QPointer<QWindow> mp_window;
    QSystemTrayIcon* mp_tray = nullptr;
    QMenu* mp_menu = nullptr;
    bool m_quitting = false;
    bool m_hiddenForPlaying = false;
};
