//---------------------------------------------------------------------------
// Filename: ConsoleTabTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ConsoleTabTests.h"
//---------------------------------------------------------------------------

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include "src/server/Server.h"
#include "tests/support/DashboardFixture.h"
#include "tests/support/QmlTestUtils.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ConsoleTabTests::ConsoleTabTests(DashboardFixture& fixture)
    : m_fixture(fixture) {}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ConsoleTabTests::initTestCase()
{
    m_fixture.setUp();
}

void ConsoleTabTests::consoleSuggestions()
{
    //Suggestions show while typing in a running server's console
    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/tabs/ServerConsoleTab.qml"));
    m_fixture.server()->setStatus(Server::RUNNING);
    QScopedPointer<QObject> tab(component.createWithInitialProperties({{"server", QVariant::fromValue(m_fixture.server())}}));
    QVERIFY2(tab, qPrintable(component.errorString()));

    QQuickWindow window;
    window.resize(900, 600);
    auto* item = qobject_cast<QQuickItem*>(tab.data());
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    QTest::qWait(100);

    auto* field = qobject_cast<QQuickItem*>(findObject(tab.data(), "consoleCommandField"));
    QVERIFY(field && field->property("enabled").toBool());
    field->forceActiveFocus();
    auto* popup = findObject(tab.data(), "consoleSuggestions");
    QVERIFY(popup);
    //Must start typing first before initial autofill opens
    QVERIFY(!popup->property("opened").toBool());

    for(const char key : QByteArray("wea")) QTest::keyClick(&window, key);
    QTRY_VERIFY(tab->property("_suggestions").toStringList().contains("weather"));
    QTRY_VERIFY(popup->property("opened").toBool());
    capture(window, "console-suggestions");

    //Accepting advances into the parameter slot and shows general options immediately
    QTest::keyClick(&window, Qt::Key_Tab);
    QCOMPARE(field->property("text").toString(), QString("weather "));
    QTRY_COMPARE(tab->property("_suggestions").toStringList(), QStringList({"clear", "rain", "thunder"}));
    QTRY_VERIFY(popup->property("opened").toBool());

    //Connected players and offline known players appear automatically for player parameters
    writeFile(m_fixture.server()->serverDir().filePath("usercache.json"), R"([{"name":"Herobrine","uuid":"1"}])");
    m_fixture.server()->setOnlinePlayers({"Steve"});
    field->setProperty("text", "kick ");
    QTRY_VERIFY(tab->property("_suggestions").toStringList().contains("Steve"));
    const QStringList kickSuggestions = tab->property("_suggestions").toStringList();
    QCOMPARE(kickSuggestions.first(), QString("Steve"));
    QVERIFY(kickSuggestions.contains("Herobrine"));
    QVERIFY(kickSuggestions.contains("@a"));
    QVERIFY(!kickSuggestions.contains("@e"));

    m_fixture.server()->setOnlinePlayers({});
    m_fixture.server()->setStatus(Server::STOPPED);

    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
}
