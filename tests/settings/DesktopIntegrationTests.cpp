//---------------------------------------------------------------------------
// Filename: DesktopIntegrationTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "DesktopIntegrationTests.h"
//---------------------------------------------------------------------------

#include <QIcon>
#include <QMenu>
#include <QSystemTrayIcon>
#include <QtTest>
#include <QWindow>

#include "src/core/DesktopSettingsHandler.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void DesktopIntegrationTests::hopperIconsAndTray()
{
    const QIcon pngIcon(QStringLiteral(":/qt/qml/Hopper/rsc/icons/hopper.png"));
    QVERIFY(!pngIcon.isNull());
    QVERIFY(!pngIcon.pixmap(64, 64).isNull());

    const QIcon svgIcon(QStringLiteral(":/qt/qml/Hopper/rsc/icons/hopper.svg"));
    QVERIFY(!svgIcon.isNull());

    QWindow window;
    DesktopSettingsHandler handler(nullptr);
    handler.attachWindow(&window);

    auto* tray = handler.findChild<QSystemTrayIcon*>();
    QVERIFY(tray);
    QVERIFY(!tray->icon().isNull());
    QVERIFY(!tray->icon().pixmap(32, 32).isNull());
    QCOMPARE(tray->toolTip(), QStringLiteral("Hopper Server Manager"));
    QVERIFY(tray->contextMenu());
    const auto actions = tray->contextMenu()->actions();
    QVERIFY(actions.size() >= 2);
    QCOMPARE(actions.first()->text(), QStringLiteral("Open Hopper"));
    QCOMPARE(actions.last()->text(), QStringLiteral("Quit Hopper"));

    //Playing only hides the window where the tray can bring it back, and
    //afterwards it shows again; a window hidden before stays hidden
    handler.showAfterPlaying();
    QVERIFY(!window.isVisible());
    window.show();
    handler.hideWhilePlaying();
    QCOMPARE(window.isVisible(), !QSystemTrayIcon::isSystemTrayAvailable());
    handler.showAfterPlaying();
    QVERIFY(window.isVisible());
}
