//---------------------------------------------------------------------------
// Filename: NewServerPopupTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NewServerPopupTests.h"
//---------------------------------------------------------------------------

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include "src/core/SettingsManager.h"
#include "src/flavor/FlavorInfo.h"
#include "tests/support/DashboardFixture.h"
#include "tests/support/QmlTestUtils.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
NewServerPopupTests::NewServerPopupTests(DashboardFixture& fixture)
    : m_fixture(fixture) {}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void NewServerPopupTests::initTestCase()
{
    m_fixture.setUp();
}

void NewServerPopupTests::newServerPopup()
{
    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/popups/NewServerPopup.qml"));
    QQuickWindow window;
    window.resize(960, 720);
    window.show();
    QScopedPointer<QObject> popup(component.createWithInitialProperties({{"parent", QVariant::fromValue(window.contentItem())}}));
    QVERIFY2(popup, qPrintable(component.errorString()));

    //Defaults changed after the popup exists still apply when it opens
    auto* defaults = SettingsManager::instance().defaultsSettings();
    const int previousXmx = defaults->javaXmx();
    defaults->setJavaXmx(3072);
    QMetaObject::invokeMethod(popup.data(), "open");
    QTRY_VERIFY(popup->property("opened").toBool());
    auto* maxRam = findObject(popup.data(), "newServerMaxRam");
    QVERIFY(maxRam);
    QCOMPARE(maxRam->property("text").toString(), QString("3072"));
    defaults->setJavaXmx(previousXmx);

    //Every flavor is offered, but only under its own type
    const auto visible = [&](const QString& name) {
        auto* button = qobject_cast<QQuickItem*>(findObject(popup.data(), name));
        return button && button->isVisible();
    };
    const auto click = [&](const char* name) { QMetaObject::invokeMethod(findObject(popup.data(), name), "click"); };

    //Memory waits under Advanced
    QVERIFY(!visible("newServerMaxRam"));
    click("newServerAdvancedButton");
    QTRY_VERIFY(visible("newServerMaxRam"));
    click("newServerAdvancedButton");
    QTRY_VERIFY(!visible("newServerMaxRam"));

    //Every flavor is visible directly across 3 rows: Vanilla, Mods, Plugins
    for(const char* flavor : {"Vanilla", "Paper", "Purpur", "Spigot", "Fabric", "Forge", "NeoForge"})
        QVERIFY2(visible(QString("flavorButton") + flavor), flavor);

    const auto itemY = [&](const char* name) {
        auto* button = qobject_cast<QQuickItem*>(findObject(popup.data(), name));
        return button ? button->mapToItem(window.contentItem(), QPointF(0, 0)).y() : -1.0;
    };
    QVERIFY(itemY("flavorButtonVanilla") < itemY("flavorButtonFabric"));
    QVERIFY(qAbs(itemY("flavorButtonFabric") - itemY("flavorButtonForge")) < 2.0);
    QVERIFY(qAbs(itemY("flavorButtonForge") - itemY("flavorButtonNeoForge")) < 2.0);
    QVERIFY(itemY("flavorButtonFabric") < itemY("flavorButtonPaper"));
    QVERIFY(qAbs(itemY("flavorButtonPaper") - itemY("flavorButtonPurpur")) < 2.0);
    QVERIFY(qAbs(itemY("flavorButtonPurpur") - itemY("flavorButtonSpigot")) < 2.0);

    auto* versionCombo = findObject(popup.data(), "newServerVersionCombo");
    QVERIFY(versionCombo);
    QTRY_COMPARE(versionCombo->property("count").toInt(), 2); //Snapshots hidden
    capture(window, "new-server-vanilla");

    click("flavorButtonNeoForge");
    QTRY_COMPARE(popup->property("_flavor").toInt(), int(FlavorInfo::NEOFORGE));

    click("flavorButtonPaper");
    QTRY_COMPARE(popup->property("_flavor").toInt(), int(FlavorInfo::PAPER));
    auto* secondaryCombo = qobject_cast<QQuickItem*>(findObject(popup.data(), "newServerSecondaryCombo"));
    QVERIFY(secondaryCombo);
    QTRY_VERIFY(secondaryCombo->isVisible());

    //The name is only complained about once one was typed
    auto* name = findObject(popup.data(), "newServerName");
    auto* create = findObject(popup.data(), "newServerCreateButton");
    QVERIFY(name && create);
    QVERIFY(!create->property("enabled").toBool());
    QVERIFY(!visible("newServerNameProblem"));
    name->setProperty("text", "survival world");
    QVERIFY(visible("newServerNameProblem"));
    QVERIFY(!create->property("enabled").toBool());
    name->setProperty("text", "Creative");
    QTRY_VERIFY(create->property("enabled").toBool());

    //Memory has to make sense, and everything has to fit the smallest window
    auto* minRam = findObject(popup.data(), "newServerMinRam");
    const QString validMin = minRam->property("text").toString();
    minRam->setProperty("text", "999999");
    QVERIFY(!create->property("enabled").toBool());
    minRam->setProperty("text", validMin);
    QTRY_VERIFY(create->property("enabled").toBool());
    capture(window, "new-server-plugins");
    popup->setProperty("_advancedSectionOpen", true);
    QTest::qWait(400);
    QVERIFY2(popup->property("implicitHeight").toDouble() <= window.height() - 24,
             qPrintable(popup->property("implicitHeight").toString()));
    capture(window, "new-server-paper");

    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
}
