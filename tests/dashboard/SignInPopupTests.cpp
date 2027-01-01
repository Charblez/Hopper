//---------------------------------------------------------------------------
// Filename: SignInPopupTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "SignInPopupTests.h"
//---------------------------------------------------------------------------

#include <QClipboard>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QNetworkProxyFactory>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include "src/account/AccountManager.h"
#include "tests/support/DashboardFixture.h"
#include "tests/support/FakeAccount.h"
#include "tests/support/FakeHttpServer.h"
#include "tests/support/QmlTestUtils.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    //Like the fixture's proxy, except that test servers can be reached
    class LocalOnlyProxies : public QNetworkProxyFactory
    {
    public:
        QList<QNetworkProxy> queryProxy(const QNetworkProxyQuery& query) override
        {
            if(query.peerHostName() == "127.0.0.1") return {QNetworkProxy::NoProxy};
            return {QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 9)};
        }
    };

    bool visible(QObject* root, const QString& name)
    {
        const auto* item = qobject_cast<QQuickItem*>(findObject(root, name));
        return item && item->isVisible();
    }
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
SignInPopupTests::SignInPopupTests(DashboardFixture& fixture)
    : m_fixture(fixture) {}

//---------------------------------------------------------------------------
// Slots
//---------------------------------------------------------------------------
void SignInPopupTests::openUrl(const QUrl& url)
{
    m_openedUrl = url;
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void SignInPopupTests::initTestCase()
{
    m_fixture.setUp();
    QNetworkProxyFactory::setApplicationProxyFactory(new LocalOnlyProxies);
}

void SignInPopupTests::signInAndOut()
{
    FakeHttpServer server;
    serveAccount(server);
    FakeHttpReply poll{400, R"({"error":"authorization_declined"})"};
    bool pending = true;
    server.route("/token", [&](const FakeHttpRequest&) {
        return pending ? FakeHttpReply{400, R"({"error":"authorization_pending"})"} : poll;
    });
    AccountManager account("app-id", fakeServices(server), new MemoryTokenStore);

    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/popups/SignInPopup.qml"));
    QQuickWindow window;
    window.resize(960, 720);
    window.show();
    QScopedPointer<QObject> popup(component.createWithInitialProperties({
        {"parent", QVariant::fromValue(window.contentItem())}, {"account", QVariant::fromValue(&account)}}));
    QVERIFY2(popup, qPrintable(component.errorString()));
    QCOMPARE(popup->objectName(), QString("signInPopup"));
    QMetaObject::invokeMethod(popup.data(), "open");
    QTRY_VERIFY(popup->property("opened").toBool());

    const auto click = [&](const char* name) { QMetaObject::invokeMethod(findObject(popup.data(), name), "click"); };
    QVERIFY(visible(popup.data(), "signInButton"));
    QVERIFY(!visible(popup.data(), "signInUnavailable"));
    QVERIFY(!visible(popup.data(), "signInError"));
    QCOMPARE(visible(popup.data(), "testPlayerButton"), account.developerAccountAvailable());
    capture(window, "sign-in-signed-out");

    //The code is copied along with opening the page
    click("signInButton");
    QTRY_VERIFY(visible(popup.data(), "signInCode"));
    QVERIFY(!visible(popup.data(), "signInButton"));
    QCOMPARE(findObject(popup.data(), "signInCode")->property("text").toString(), QString("ABCD1234"));
    QDesktopServices::setUrlHandler("https", this, "openUrl");
    click("signInOpenPageButton");
    QDesktopServices::unsetUrlHandler("https");
    QCOMPARE(m_openedUrl, QUrl("https://www.microsoft.com/link"));
    QCOMPARE(QGuiApplication::clipboard()->text(), QString("ABCD1234"));
    capture(window, "sign-in-code");

    click("signInCancelButton");
    QTRY_VERIFY(visible(popup.data(), "signInButton"));
    QVERIFY(!visible(popup.data(), "signInCode"));

    pending = false;
    click("signInButton");
    QVERIFY(visible(popup.data(), "signInSpinner"));
    QTRY_VERIFY(visible(popup.data(), "signInError"));
    QVERIFY(visible(popup.data(), "signInButton"));
    capture(window, "sign-in-error");

    poll = {200, R"({"access_token":"secret-microsoft","refresh_token":"secret-refresh"})"};
    click("signInButton");
    QTRY_VERIFY(visible(popup.data(), "signInPlayerName"));
    QCOMPARE(findObject(popup.data(), "signInPlayerName")->property("text").toString(), QString("Steve"));
    QVERIFY(!visible(popup.data(), "signInSpinner"));
    QVERIFY(!visible(popup.data(), "testPlayerButton"));
    capture(window, "sign-in-signed-in");

    click("signOutButton");
    QTRY_VERIFY(visible(popup.data(), "signInButton"));
    QCOMPARE(warningsOf(warnings), QStringList());
}

void SignInPopupTests::accountButton()
{
    AccountManager& account = AccountManager::instance();
    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/widgets/AccountButton.qml"));
    QQuickWindow window;
    window.resize(960, 720);
    window.show();
    QScopedPointer<QQuickItem> button(qobject_cast<QQuickItem*>(component.createWithInitialProperties({
        {"parent", QVariant::fromValue(window.contentItem())}, {"width", 180}})));
    QVERIFY2(button, qPrintable(component.errorString()));
    QCOMPARE(button->objectName(), QString("accountButton"));
    QCOMPARE(button->property("text").toString(), QString("Sign in"));
    capture(window, "account-button-signed-out");

    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, QPoint(90, int(button->height() / 2)));
    QObject* popup = findObject(button.data(), "signInPopup");
    QVERIFY(popup);
    QTRY_VERIFY(popup->property("opened").toBool());
    QCOMPARE(visible(popup, "signInButton"), account.available());
    QCOMPARE(visible(popup, "signInUnavailable"), !account.available());
    capture(window, "sign-in-unavailable");

    if(account.developerAccountAvailable())
    {
        findObject(popup, "testPlayerField")->setProperty("text", "Steve");
        QMetaObject::invokeMethod(findObject(popup, "testPlayerButton"), "click");
        QTRY_COMPARE(button->property("text").toString(), QString("Steve"));
        QMetaObject::invokeMethod(popup, "close");
        QTRY_VERIFY(!popup->property("visible").toBool());
        capture(window, "account-button-signed-in");
        button->setProperty("collapsed", true);
        button->setWidth(50);
        capture(window, "account-button-collapsed");
        account.signOut();
        QCOMPARE(button->property("text").toString(), QString("Sign in"));
    }
    QCOMPARE(warningsOf(warnings), QStringList());
}
