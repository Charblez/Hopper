//---------------------------------------------------------------------------
// Filename: GameFileTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "GameFileTests.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QtTest>

#include "src/client/GameFileDownloader.h"
#include "src/client/GamePaths.h"
#include "src/client/JavaRuntimeInstaller.h"
#include "src/java/JavaRuntimeManager.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QByteArray sha1(const QByteArray& data)
    {
        return QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex();
    }

    //Waits for the end and returns why it failed, empty when it worked
    template<typename T> QString outcome(T& subject, const std::function<void()>& start)
    {
        QSignalSpy finished(&subject, &T::finished);
        QSignalSpy failed(&subject, &T::failed);
        start();
        if(!QTest::qWaitFor([&]() { return !finished.isEmpty() || !failed.isEmpty(); }, 15000)) return "timed out";
        return failed.isEmpty() ? QString() : failed.first().first().toString();
    }

    QJsonObject rawFile(const QString& url, const QByteArray& body, bool executable = false)
    {
        return {{"type", "file"}, {"executable", executable},
                {"downloads", QJsonObject{{"raw", QJsonObject{{"url", url}, {"sha1", QString(sha1(body))},
                                                              {"size", body.size()}}}}}};
    }

    void serveRuntime(FakeHttpServer& server, const QJsonObject& files)
    {
        const QByteArray manifest = QJsonDocument(QJsonObject{{"files", files}}).toJson();
        server.serve("/manifest.json", manifest);
        const QJsonObject entry{{"manifest", QJsonObject{{"url", server.url("/manifest.json")},
                                                         {"sha1", QString(sha1(manifest))}, {"size", manifest.size()}}}};
        const QJsonObject platform{{"java-runtime-delta", QJsonArray{entry}}};
        server.serve("/all.json", QJsonDocument(QJsonObject{{JavaRuntimeInstaller::platform(), platform}}).toJson());
    }

    QStringList filesUnder(const QString& folder)
    {
        return QDir(folder).entryList(QDir::Files | QDir::Hidden, QDir::Name);
    }
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void GameFileTests::init()
{
    mp_folder.reset(new QTemporaryDir);
    mp_server.reset(new FakeHttpServer);
    GamePaths::setRoot(mp_folder->path());
    JavaRuntimeInstaller::setListUrl(mp_server->url("/all.json"));
}

void GameFileTests::cleanup()
{
    GamePaths::setRoot({});
    JavaRuntimeInstaller::setListUrl({});
}

void GameFileTests::downloadsOnlyWhatIsMissing()
{
    const QDir folder(mp_folder->path());
    QList<GameFile> files;
    for(int i = 0; i < 40; ++i)
    {
        const QByteArray body = "file " + QByteArray::number(i);
        const QString name = "/" + QString::number(i);
        mp_server->serve(name, body);
        files.append({mp_server->url(name), folder.filePath("a/b" + name), sha1(body), body.size()});
    }
    writeFile(files[0].path, "file 0");
    writeFile(files[1].path, "FILE 1");     //Right size, wrong contents
    writeFile(files[2].path, "old");
    files[3].sha1.clear();
    files[3].size = -1;
    files.append(files[4]);

    GameFileDownloader downloader;
    QSignalSpy progress(&downloader, &GameFileDownloader::progress);
    QCOMPARE(outcome(downloader, [&]() { downloader.start(files); }), QString());
    for(int i = 0; i < 40; ++i) QCOMPARE(readFile(files[i].path), "file " + QByteArray::number(i));
    QCOMPARE(mp_server->requests.size(), 39);
    QCOMPARE(mp_server->count("/0"), 0);
    QCOMPARE(filesUnder(folder.filePath("a/b")).size(), 40);
    QCOMPARE(progress.last().at(0), progress.last().at(1));

    QCOMPARE(outcome(downloader, [&]() { downloader.start(files); }), QString());
    QCOMPARE(mp_server->requests.size(), 39);
    QCOMPARE(outcome(downloader, [&]() { downloader.start({}); }), QString());
}

void GameFileTests::refusesDamagedFile()
{
    const QString path = mp_folder->filePath("client.jar");
    writeFile(path, "old");
    mp_server->serve("/client.jar", "tampered");
    GameFileDownloader downloader;
    const QString error = outcome(downloader, [&]()
    {
        downloader.start({{mp_server->url("/client.jar"), path, sha1("original"), 8}});
    });
    QVERIFY2(error.contains("client.jar") && error.contains("damaged"), qPrintable(error));

    //What was there isn't replaced, and no partial file is left
    QCOMPARE(readFile(path), QByteArray("old"));
    QTRY_COMPARE(filesUnder(mp_folder->path()), QStringList({"client.jar"}));
}

void GameFileTests::retriesServerErrors()
{
    int requests = 0;
    mp_server->route("/flaky", [&requests](const FakeHttpRequest&)
    {
        return ++requests < 3 ? FakeHttpReply{503, {}} : FakeHttpReply{200, "ok"};
    });
    GameFileDownloader downloader;
    const QString path = mp_folder->filePath("flaky");
    QCOMPARE(outcome(downloader, [&]() { downloader.start({{mp_server->url("/flaky"), path, {}, -1}}); }), QString());
    QCOMPARE(readFile(path), QByteArray("ok"));
    QCOMPARE(requests, 3);
}

void GameFileTests::namesMissingFile()
{
    GameFileDownloader downloader;
    const QString error = outcome(downloader, [&]()
    {
        downloader.start({{mp_server->url("/gone"), mp_folder->filePath("gone.jar"), {}, -1}});
    });
    QVERIFY2(error.contains("gone.jar"), qPrintable(error));
    QVERIFY(!QFileInfo::exists(mp_folder->filePath("gone.jar")));

    const QString built = outcome(downloader, [&]()
    {
        downloader.start({{QString(), mp_folder->filePath("built.jar"), {}, -1}});
    });
    QVERIFY2(built.contains("built.jar"), qPrintable(built));
}

void GameFileTests::cancelKeepsNothingBehind()
{
    QList<GameFile> files;
    for(int i = 0; i < 30; ++i)
    {
        const QString name = "/" + QString::number(i);
        mp_server->serve(name, QByteArray(200000, 'x'));
        files.append({mp_server->url(name), mp_folder->path() + name, {}, 200000});
    }
    GameFileDownloader downloader;
    QSignalSpy finished(&downloader, &GameFileDownloader::finished);
    QSignalSpy failed(&downloader, &GameFileDownloader::failed);

    //As soon as the first request arrives, so most files are still waiting
    mp_server->route("/0", [&downloader](const FakeHttpRequest&)
    {
        QMetaObject::invokeMethod(&downloader, &GameFileDownloader::cancel, Qt::QueuedConnection);
        return FakeHttpReply{200, QByteArray(200000, 'x')};
    });
    downloader.start(files);
    QTRY_VERIFY(!mp_server->requests.isEmpty());
    QTest::qWait(300);
    QVERIFY(finished.isEmpty() && failed.isEmpty());
    for(const QString& file : filesUnder(mp_folder->path())) QVERIFY2(!file.endsWith(".part"), qPrintable(file));
}

void GameFileTests::installsJavaRuntime()
{
    if(JavaRuntimeInstaller::platform() != "linux") QSKIP("The fake runtime has the Linux layout");
    mp_server->serve("/java", "#!/bin/sh\n");
    mp_server->serve("/legal", "text");
    serveRuntime(*mp_server, {{"bin", QJsonObject{{"type", "directory"}}},
                              {"conf/empty", QJsonObject{{"type", "directory"}}},
                              {"bin/java", rawFile(mp_server->url("/java"), "#!/bin/sh\n", true)},
                              {"legal/a", rawFile(mp_server->url("/legal"), "text")},
                              {"legal/b/link", QJsonObject{{"type", "link"}, {"target", "../a"}}}});

    JavaRuntimeInstaller installer;
    QSignalSpy finished(&installer, &JavaRuntimeInstaller::finished);
    QCOMPARE(outcome(installer, [&]() { installer.start("java-runtime-delta", 21); }), QString());
    const QDir runtime(GamePaths::runtimes().filePath("java-runtime-delta"));
    QCOMPARE(finished.first().first().toString(), runtime.filePath("bin/java"));
    QVERIFY(QFileInfo(runtime.filePath("bin/java")).isExecutable());
    QVERIFY(!QFileInfo(runtime.filePath("legal/a")).isExecutable());
    QVERIFY(QFileInfo(runtime.filePath("conf/empty")).isDir());
    QCOMPARE(readFile(runtime.filePath("legal/b/link")), QByteArray("text"));

    const qsizetype requests = mp_server->requests.size();
    QCOMPARE(outcome(installer, [&]() { installer.start("java-runtime-delta", 21); }), QString());
    QCOMPARE(mp_server->requests.size(), requests);
}

void GameFileTests::refusesUnsafeRuntime_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<QString>("target");
    QTest::newRow("file") << "../evil" << QString();
    QTest::newRow("absolute file") << "/tmp/evil" << QString();
    QTest::newRow("link") << "lib/evil" << "../../evil";
    QTest::newRow("absolute link") << "lib/evil" << "/etc/passwd";
}

void GameFileTests::refusesUnsafeRuntime()
{
    QFETCH(QString, path);
    QFETCH(QString, target);
    if(JavaRuntimeInstaller::platform().isEmpty()) QSKIP("Mojang has no runtime for this system");
    mp_server->serve("/evil", "evil");
    serveRuntime(*mp_server, {{path, target.isEmpty() ? rawFile(mp_server->url("/evil"), "evil")
                                                      : QJsonObject{{"type", "link"}, {"target", target}}}});
    JavaRuntimeInstaller installer;
    const QString error = outcome(installer, [&]() { installer.start("java-runtime-delta", 21); });
    QVERIFY2(error.contains("unsafe path"), qPrintable(error));
    QCOMPARE(mp_server->count("/evil"), 0);
}

void GameFileTests::runtimePlatforms()
{
    auto runtime = [](const QString& url) { return QJsonArray{QJsonObject{{"manifest", QJsonObject{{"url", url}}}}}; };
    const QJsonObject list{{"windows-x64", QJsonObject{{"jre-legacy", runtime("win")}}},
                           {"windows-arm64", QJsonObject{{"jre-legacy", QJsonArray()}, {"delta", runtime("arm")}}},
                           {"mac-os", QJsonObject{{"jre-legacy", runtime("mac")}}},
                           {"linux", QJsonObject{{"jre-legacy", QJsonArray()}}}};
    auto url = [&list](const QString& platform, const QString& component)
    {
        return JavaRuntimeInstaller::findRuntime(list, platform, component).value("url").toString();
    };
    QCOMPARE(url("windows-arm64", "jre-legacy"), QString("win"));
    QCOMPARE(url("windows-arm64", "delta"), QString("arm"));
    QCOMPARE(url("mac-os-arm64", "jre-legacy"), QString("mac"));
    QCOMPARE(url("linux", "jre-legacy"), QString());
}

void GameFileTests::usesExactInstalledJava()
{
    //Mojang's list has nothing for this system, as on Linux ARM
    mp_server->serve("/all.json", R"({"gamecore": {"java-runtime-delta": []}})");
    JavaRuntimeListModel* p_model = JavaRuntimeManager::instance().runtimeListModel();
    p_model->setRuntimes({{"/opt/java98/bin/java", "98", 98, "Installed"}, {"/opt/java97/bin/java", "97", 97, "Installed"}});

    JavaRuntimeInstaller installer;
    QSignalSpy finished(&installer, &JavaRuntimeInstaller::finished);
    QCOMPARE(outcome(installer, [&]() { installer.start("java-runtime-delta", 97); }), QString());
    QCOMPARE(finished.first().first().toString(), QString("/opt/java97/bin/java"));

    //Looks once more before giving up, and a newer Java doesn't count
    const QString error = outcome(installer, [&]() { installer.start("java-runtime-delta", 96); });
    QVERIFY2(error.contains("Install Java 96"), qPrintable(error));
    p_model->setRuntimes({});
}
