//---------------------------------------------------------------------------
// Filename: ModWebTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModWebTests.h"
//---------------------------------------------------------------------------

#include <QQmlComponent>
#include <QQmlEngine>
#include <QScopedPointer>
#include <QSignalSpy>
#include <QtQml>
#include <QtTest>

#include "src/core/NotificationManager.h"
#include "src/mods/InstalledModsModel.h"
#include "src/mods/ModBrowserModel.h"
#include "src/mods/ModManager.h"
#include "src/server/Server.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QString mf_runModHtml(QQmlEngine& arg_engine, const char* arg_fn, const QString& arg_input, int arg_width = 400)
    {
        QQmlComponent component(&arg_engine);
        component.setData("import QtQml\nimport \"qrc:/qt/qml/Hopper/qml/widgets/mods/ModHtml.js\" as ModHtml\n"
                          "QtObject { function run(name, page, width) { return ModHtml[name](page, width) } }", QUrl());
        QScopedPointer<QObject> obj(component.create());
        if(!obj) return component.errorString();

        QVariant result;
        QMetaObject::invokeMethod(obj.data(), "run", Q_RETURN_ARG(QVariant, result),
                                  Q_ARG(QVariant, QString::fromLatin1(arg_fn)),
                                  Q_ARG(QVariant, arg_input),
                                  Q_ARG(QVariant, arg_width));
        return result.toString();
    }
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ModWebTests::modHtmlSanitizerBlocksUnsafeContent()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);

    const QString hostile =
        "<script>alert(1)</script><style>body{display:none}</style>"
        "<iframe src='https://evil.example'>frame</iframe><!-- secret -->"
        "<img src='file:///etc/passwd' onerror='alert(1)'>"
        "<img src='data:image/svg+xml,<svg onload=alert(1)>'>"
        "<img src='\\\\server\\share\\x.png'>"
        "<a href='javascript:alert(1)' onclick='bad()'>js</a>"
        "<a href='vbscript:msgbox(1)'>vb</a>"
        "<a href='file:///C:/Windows/win.ini'>local</a>"
        "<object data='evil.swf'>obj</object><embed src='evil.swf'>"
        "<p style='position:fixed;background:url(file:///a);text-align:center'>text</p>";

    const QString cleaned = mf_runModHtml(engine, "clean", hostile);
    for(const char* forbidden : {"script", "style>body", "iframe", "secret", "onerror", "onclick",
                                 "javascript:", "vbscript:", "file:", "data:", "object", "embed",
                                 "position:fixed", "background:", "<img", "href="})
        QVERIFY2(!cleaned.contains(QLatin1String(forbidden), Qt::CaseInsensitive),
                 qPrintable(QString("Found '%1' in: %2").arg(forbidden, cleaned)));
    QVERIFY(cleaned.contains(QStringLiteral("align=\"center\"")));
    QVERIFY(cleaned.contains(QStringLiteral("text")));
    QVERIFY(warnings.isEmpty());
}

void ModWebTests::modHtmlSanitizerAllowsSafeMarkupAndMarkdown()
{
    QQmlEngine engine;
    const QString gifHtml = mf_runModHtml(engine, "clean", "<img src='//cdn.example/demo.gif' alt='Demo'>");
    QVERIFY(gifHtml.contains(QStringLiteral("<a href=\"https://cdn.example/demo.gif\">")));
    QVERIFY(!gifHtml.contains(QStringLiteral("<img")));

    const QString imgHtml = mf_runModHtml(engine, "clean", "<img src='https://cdn.example/pic.png' width='900' alt='Pic'>", 320);
    QVERIFY(imgHtml.contains(QStringLiteral("width=\"320\"")));
    QVERIFY(imgHtml.contains(QStringLiteral("src=\"https://cdn.example/pic.png\"")));

    const QString renamed = mf_runModHtml(engine, "clean", "<del>a</del><ins>b</ins><kbd>c</kbd><section>d</section><strike>e</strike>");
    QCOMPARE(renamed, QStringLiteral("<s>a</s><u>b</u><code>c</code><div>d</div><s>e</s>"));

    const QString md = mf_runModHtml(engine, "fromMarkdown", "# Title\n\n[Link](https://example.com) and ![Bad](file:///x)");
    QVERIFY(md.contains(QStringLiteral("<h1>Title</h1>")));
    QVERIFY(md.contains(QStringLiteral("<a href=\"https://example.com\">Link</a>")));
    QVERIFY(!md.contains(QStringLiteral("file:")));
}

void ModWebTests::modInstallerClearsFailedRequest()
{
    qmlRegisterType<ModManager>("Hopper", 1, 0, "ModManager");
    qmlRegisterUncreatableType<InstalledModsModel>("Hopper", 1, 0, "InstalledModsModel", "");
    qmlRegisterUncreatableType<ModBrowserModel>("Hopper", 1, 0, "ModBrowserModel", "");
    qmlRegisterUncreatableType<Server>("Hopper", 1, 0, "Server", "");
    qmlRegisterSingletonInstance("Hopper", 1, 0, "NotificationManager", &NotificationManager::instance());

    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/Hopper/qml/widgets/mods/ModInstaller.qml"));
    QVERIFY2(component.isReady(), qPrintable(component.errorString()));

    ModManager manager;
    Server server;
    server.setStatus(Server::STOPPED);
    manager.setServer(&server);

    QScopedPointer<QObject> installer(component.createWithInitialProperties({
        {"manager", QVariant::fromValue(&manager)},
        {"networkOnline", true}
    }));
    QVERIFY2(installer, qPrintable(component.errorString()));

    const auto isInstalled = [&](const QString& id) {
        QVariant result;
        QMetaObject::invokeMethod(installer.data(), "isInstalled", Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, id));
        return result.toBool();
    };

    //Simulate optimistic install request, then failure of that single project
    installer->setProperty("_requested", QVariantMap{{"projA", true}, {"projB", true}});
    QVERIFY(isInstalled("projA"));
    QVERIFY(isInstalled("projB"));

    emit manager.projectInstallFailed("projA");
    QVERIFY(!isInstalled("projA"));
    QVERIFY(isInstalled("projB"));

    //Finishing the run clears any remaining un-installed optimistic entries
    emit manager.installFinished();
    QVERIFY(!isInstalled("projB"));
    QVERIFY2(warnings.isEmpty(), qPrintable(warnings.isEmpty() ? QString() : QStringLiteral("QML warnings emitted")));
}
