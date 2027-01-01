//---------------------------------------------------------------------------
// Filename: NewInstancePopupTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NewInstancePopupTests.h"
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
NewInstancePopupTests::NewInstancePopupTests(DashboardFixture& fixture)
    : m_fixture(fixture) {}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void NewInstancePopupTests::initTestCase()
{
    m_fixture.setUp();
}

void NewInstancePopupTests::newServerPopup()
{
    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/popups/NewInstancePopup.qml"));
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
    auto* maxRam = findObject(popup.data(), "newInstanceMaxRam");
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
    QVERIFY(!visible("newInstanceMaxRam"));
    click("newInstanceAdvancedButton");
    QTRY_VERIFY(visible("newInstanceMaxRam"));
    click("newInstanceAdvancedButton");
    QTRY_VERIFY(!visible("newInstanceMaxRam"));

    for(const char* flavor : {"Paper", "Purpur", "Spigot", "Fabric", "Forge", "NeoForge"})
        QVERIFY2(findObject(popup.data(), QString("flavorButton") + flavor), flavor);

    auto* versionCombo = findObject(popup.data(), "newInstanceVersionCombo");
    QVERIFY(versionCombo);
    QTRY_COMPARE(versionCombo->property("count").toInt(), 2); //Snapshots hidden
    capture(window, "new-server-vanilla");

    QVERIFY(!visible("flavorButtonPaper"));
    QVERIFY(!visible("flavorButtonFabric"));

    click("serverTypeMods");
    QTRY_COMPARE(popup->property("_flavor").toInt(), int(FlavorInfo::FABRIC));
    QTRY_VERIFY(visible("flavorButtonNeoForge"));
    QVERIFY(!visible("flavorButtonPaper"));
    click("flavorButtonNeoForge");
    QTRY_COMPARE(popup->property("_flavor").toInt(), int(FlavorInfo::NEOFORGE));

    click("serverTypePlugins");
    QTRY_COMPARE(popup->property("_flavor").toInt(), int(FlavorInfo::PAPER));
    auto* secondaryCombo = qobject_cast<QQuickItem*>(findObject(popup.data(), "newInstanceSecondaryCombo"));
    QVERIFY(secondaryCombo);
    QTRY_VERIFY(secondaryCombo->isVisible());
    QVERIFY(visible("flavorButtonPurpur") && visible("flavorButtonSpigot"));
    QVERIFY(!visible("flavorButtonNeoForge"));

    //The name is only complained about once one was typed
    auto* name = findObject(popup.data(), "newInstanceName");
    auto* create = findObject(popup.data(), "newInstanceCreateButton");
    QVERIFY(name && create);
    QVERIFY(!create->property("enabled").toBool());
    QVERIFY(!visible("newInstanceNameProblem"));
    name->setProperty("text", "survival world");
    QVERIFY(visible("newInstanceNameProblem"));
    QVERIFY(!create->property("enabled").toBool());
    name->setProperty("text", "Creative");
    QTRY_VERIFY(create->property("enabled").toBool());

    //Memory has to make sense, and everything has to fit the smallest window
    auto* minRam = findObject(popup.data(), "newInstanceMinRam");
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
