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
    window.resize(900, 760);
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

    for(const char* flavor : {"Vanilla", "Paper", "Purpur", "Spigot", "Fabric", "Forge", "NeoForge"})
        QVERIFY2(findObject(popup.data(), QString("flavorButton") + flavor), flavor);

    auto* versionCombo = findObject(popup.data(), "newServerVersionCombo");
    QVERIFY(versionCombo);
    QTRY_COMPARE(versionCombo->property("count").toInt(), 2); //Snapshots hidden
    capture(window, "new-server-vanilla");

    QMetaObject::invokeMethod(findObject(popup.data(), "flavorButtonPaper"), "click");
    QTRY_COMPARE(popup->property("_flavor").toInt(), int(FlavorInfo::PAPER));
    auto* secondaryCombo = qobject_cast<QQuickItem*>(findObject(popup.data(), "newServerSecondaryCombo"));
    QVERIFY(secondaryCombo);
    QTRY_VERIFY(secondaryCombo->isVisible());
    popup->setProperty("_advancedSectionOpen", true);
    capture(window, "new-server-paper");

    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
}
