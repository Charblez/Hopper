//---------------------------------------------------------------------------
// Filename: ZipArchiveTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ZipArchiveTests.h"
//---------------------------------------------------------------------------

#include <atomic>

#include <QTemporaryDir>
#include <QtTest>

#include "src/mods/ModpackFiles.h"
#include "src/mods/ZipArchive.h"
#include "tests/support/TestFiles.h"
#include "tests/support/ZipBuilder.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ZipArchiveTests::roundTrip()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    const QString path = dir.filePath("pack.zip");
    //Larger than the reader's 64 KiB chunks, both ways
    const QByteArray large = QByteArray("0123456789abcdef").repeated(20000);
    const QString accented = QString::fromUtf8("config/caf\u00e9.txt");
    writeFile(path, buildZip({{"manifest.json", "{}"}, {"overrides/", ""},
                              {"overrides/stored.bin", large}, {"overrides/deflated.bin", large, true},
                              {"overrides/empty.txt", ""}, {"windows\\style.txt", "slashes", true},
                              {accented.toUtf8(), "utf8"}}, "a comment"));

    ZipArchive archive(path);
    QString error;
    QVERIFY2(archive.open(&error), qPrintable(error));

    const QDir out(dir.filePath("out"));
    QVERIFY2(archive.extractAll(out.path(), &error), qPrintable(error));
    QVERIFY(error.isEmpty());
    QCOMPARE(readFile(out.filePath("manifest.json")), QByteArray("{}"));
    QVERIFY(QFileInfo(out.filePath("overrides")).isDir());
    QCOMPARE(readFile(out.filePath("overrides/stored.bin")), large);
    QCOMPARE(readFile(out.filePath("overrides/deflated.bin")), large);
    QVERIFY(QFile::exists(out.filePath("overrides/empty.txt")));
    QCOMPARE(readFile(out.filePath("windows/style.txt")), QByteArray("slashes"));
    QCOMPARE(readFile(out.filePath(accented)), QByteArray("utf8"));
}

void ZipArchiveTests::safePaths_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<bool>("safe");
    QTest::newRow("file") << "mods/a.jar" << true;
    QTest::newRow("backslashes") << "mods\\a.jar" << true;
    QTest::newRow("dots in a name") << "mods/..a..jar" << true;
    QTest::newRow("empty") << "" << false;
    QTest::newRow("blank") << "  " << false;
    QTest::newRow("parent") << "../a.jar" << false;
    QTest::newRow("only parent") << ".." << false;
    QTest::newRow("nested parent") << "mods/../../a.jar" << false;
    QTest::newRow("backslash parent") << "mods\\..\\..\\a.jar" << false;
    QTest::newRow("absolute") << "/etc/passwd" << false;
    QTest::newRow("only a slash") << "/" << false;
    QTest::newRow("network share") << "\\\\host\\share\\a.jar" << false;
    QTest::newRow("drive") << "C:\\a.jar" << false;
    QTest::newRow("drive relative") << "C:a.jar" << false;
    QTest::newRow("alternate stream") << "a.jar:hidden" << false;
}

void ZipArchiveTests::safePaths()
{
    QFETCH(QString, path);
    QFETCH(bool, safe);
    QCOMPARE(ZipArchive::isSafeRelativePath(path), safe);

    QTemporaryDir directory;
    const QString joined = ZipArchive::safeJoin(directory.path(), path);
    QCOMPARE(!joined.isEmpty(), safe);
    if(safe) QVERIFY(joined.startsWith(QDir(directory.path()).absolutePath() + '/'));
}

void ZipArchiveTests::extractRejectsUnsafePaths_data()
{
    QTest::addColumn<QByteArray>("name");
    QTest::newRow("parent") << QByteArray("../evil.txt");
    QTest::newRow("nested parent") << QByteArray("mods/../../evil.txt");
    QTest::newRow("backslash parent") << QByteArray("..\\evil.txt");
    QTest::newRow("parent folder") << QByteArray("../evil.txt/");
    QTest::newRow("absolute") << QByteArray(); //Filled in with a real writable path
    QTest::newRow("drive") << QByteArray("C:\\evil.txt");
}

void ZipArchiveTests::extractRejectsUnsafePaths()
{
    QFETCH(QByteArray, name);
    QTemporaryDir directory;
    const QDir dir(directory.path());
    if(name.isEmpty()) name = dir.absoluteFilePath("evil.txt").toUtf8();
    writeFile(dir.filePath("pack.zip"), buildZip({{name, "evil"}}));

    ZipArchive archive(dir.filePath("pack.zip"));
    QString error;
    QVERIFY(archive.open(&error));
    QVERIFY(!archive.extractAll(dir.filePath("out"), &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!QFileInfo::exists(dir.filePath("evil.txt")));
    QVERIFY(QDir(dir.filePath("out")).isEmpty());
}

void ZipArchiveTests::openRejectsUnreadableArchives_data()
{
    const QByteArray valid = buildZip({{"a.txt", "contents"}});
    const qsizetype endRecord = valid.size() - 22;
    QTest::addColumn<QByteArray>("contents");
    QTest::newRow("empty") << QByteArray();
    QTest::newRow("too short") << QByteArray("PK");
    QTest::newRow("not a zip") << QByteArray(4096, 'x');
    QTest::newRow("cut short") << valid.first(endRecord);

    QByteArray badDirectory = valid;
    badDirectory[badDirectory.indexOf("PK\x01\x02")] = 'X';
    QTest::newRow("bad directory signature") << badDirectory;

    QByteArray missingEntry = valid;
    missingEntry[endRecord + 10] = 2;
    QTest::newRow("fewer entries than declared") << missingEntry;

    QByteArray outside = valid;
    outside[endRecord + 18] = 0x7F;
    QTest::newRow("directory beyond the end") << outside;

    QByteArray zip64 = valid;
    zip64.replace(endRecord + 16, 4, QByteArray(4, '\xFF'));
    QTest::newRow("zip64") << zip64;
}

void ZipArchiveTests::openRejectsUnreadableArchives()
{
    QFETCH(QByteArray, contents);
    QTemporaryDir directory;
    const QString path = QDir(directory.path()).filePath("pack.zip");
    writeFile(path, contents);

    QString error;
    QVERIFY(!ZipArchive(path).open(&error));
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(!ZipArchive(path + ".missing").open(&error));
    QVERIFY(!error.isEmpty());
}

void ZipArchiveTests::extractRejectsDamagedEntries_data()
{
    const QByteArray body = QByteArray("some text ").repeated(100);
    QTest::addColumn<QByteArray>("archive");
    QTest::newRow("bad checksum, stored") << buildZip({{.name = "a.txt", .contents = body, .crc = 1}});
    QTest::newRow("bad checksum, deflated") << buildZip({{.name = "a.txt", .contents = body, .deflated = true, .crc = 1}});
    //A small declared size must stop a decompression bomb
    QTest::newRow("larger than declared") << buildZip({{.name = "a.txt", .contents = body, .deflated = true, .uncompressedSize = 10}});
    QTest::newRow("smaller than declared") << buildZip({{.name = "a.txt", .contents = body, .deflated = true, .uncompressedSize = 5000}});
    QTest::newRow("encrypted") << buildZip({{.name = "a.txt", .contents = body, .flags = 1}});
    QTest::newRow("unsupported compression") << buildZip({{.name = "a.txt", .contents = body, .method = 12}});
    QTest::newRow("stored data read as deflate") << buildZip({{.name = "a.txt", .contents = body, .method = 8}});

    QByteArray badLocalHeader = buildZip({{"a.txt", body}});
    badLocalHeader[0] = 'X';
    QTest::newRow("bad local header") << badLocalHeader;
}

void ZipArchiveTests::extractRejectsDamagedEntries()
{
    QFETCH(QByteArray, archive);
    QTemporaryDir directory;
    const QDir dir(directory.path());
    writeFile(dir.filePath("pack.zip"), archive);

    ZipArchive zip(dir.filePath("pack.zip"));
    QString error;
    QVERIFY2(zip.open(&error), qPrintable(error));

    //No partial file is left behind
    QVERIFY(!zip.extractAll(dir.filePath("out"), &error));
    QVERIFY(error.contains("a.txt"));
    QVERIFY(!QFile::exists(dir.filePath("out/a.txt")));
}

void ZipArchiveTests::extractRejectsArchivesLargerThanTheDrive()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    //Declares about 20 TB in total, in a file of a few hundred KB
    QList<ZipBuilderEntry> entries;
    for(int i = 0; i < 5000; ++i)
        entries.append({.name = QByteArray::number(i), .contents = "small", .deflated = true, .uncompressedSize = 0xFFFFFFFELL});
    writeFile(dir.filePath("pack.zip"), buildZip(entries));

    ZipArchive archive(dir.filePath("pack.zip"));
    QString error;
    QVERIFY2(archive.open(&error), qPrintable(error));
    QVERIFY(!archive.extractAll(dir.filePath("out"), &error));
    QVERIFY2(error.contains("maximum extraction size"), qPrintable(error));
    QVERIFY(QDir(dir.filePath("out")).isEmpty());
}

void ZipArchiveTests::extractEnforcesLimitsAndCancel()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());

    //Too many entries rejected at open()
    const QString manyPath = dir.filePath("many.zip");
    QList<ZipBuilderEntry> many;
    for(int i = 0; i < 6; ++i) many.append({QByteArray::number(i) + ".txt", "x"});
    writeFile(manyPath, buildZip(many));
    {
        ZipArchive archive(manyPath);
        ZipArchive::Limits limits;
        limits.maxEntryCount = 5;
        archive.setLimits(limits);
        QString error;
        QVERIFY(!archive.open(&error));
        QVERIFY(error.contains("too many"));
    }

    //Per-entry uncompressed size limit
    const QByteArray payload = QByteArray(2048, 'a');
    const QString bombPath = dir.filePath("bomb.zip");
    writeFile(bombPath, buildZip({{"big.bin", payload, true}}));
    {
        ZipArchive archive(bombPath);
        ZipArchive::Limits limits;
        limits.maxEntryBytes = 1024;
        archive.setLimits(limits);
        QString error;
        QVERIFY2(archive.open(&error), qPrintable(error));
        QVERIFY(!archive.extractAll(dir.filePath("out-entry"), &error));
        QVERIFY(error.contains("maximum extraction size"));
    }

    //Compression ratio zip-bomb guard
    {
        ZipArchive archive(bombPath);
        ZipArchive::Limits limits;
        limits.minRatioCheckBytes = 1024;
        limits.maxCompressionRatio = 10;
        archive.setLimits(limits);
        QString error;
        QVERIFY2(archive.open(&error), qPrintable(error));
        QVERIFY(!archive.extractAll(dir.filePath("out-ratio"), &error));
        QVERIFY(error.contains("compression ratio"));
    }

    //Total size limit across entries
    const QString totalPath = dir.filePath("total.zip");
    writeFile(totalPath, buildZip({{"a.txt", QByteArray(600, 'a')}, {"b.txt", QByteArray(600, 'b')}}));
    {
        ZipArchive archive(totalPath);
        ZipArchive::Limits limits;
        limits.maxEntryBytes = 1000;
        limits.maxTotalBytes = 1000;
        archive.setLimits(limits);
        QString error;
        QVERIFY2(archive.open(&error), qPrintable(error));
        QVERIFY(!archive.extractAll(dir.filePath("out-total"), &error));
        QVERIFY(error.contains("maximum extraction size"));
    }

    //Cooperative cancellation stops extraction cleanly
    {
        std::atomic_bool cancelled(true);
        ZipArchive archive(totalPath);
        QString error;
        QVERIFY2(archive.open(&error), qPrintable(error));
        QVERIFY(!archive.extractAll(dir.filePath("out-cancel"), &error, &cancelled));
        QCOMPARE(error, QStringLiteral("Cancelled"));
        QVERIFY(!QFile::exists(dir.filePath("out-cancel/a.txt")));
    }
}

void ZipArchiveTests::packsCannotReplaceHoppersFiles_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<bool>("isProtected");
    QTest::newRow("metadata") << "metadata.json" << true;
    QTest::newRow("metadata uppercase") << "METADATA.JSON" << true;
    QTest::newRow("metadata trailing dot") << "metadata.json." << true;
    QTest::newRow("metadata trailing space") << "metadata.json " << true;
    QTest::newRow("metadata dots and spaces") << "metadata.json. . " << true;
    QTest::newRow("metadata ADS") << "metadata.json::$DATA" << true;
    QTest::newRow("metadata parent traversal") << "mods/../metadata.json." << true;
    QTest::newRow("dot segment") << "./metadata.json" << true;
    QTest::newRow("backslash dot segment") << ".\\metadata.json" << true;
    QTest::newRow("double slash") << ".//metadata.json" << true;
    QTest::newRow("player history") << "Hopper_Players.json" << true;
    QTest::newRow("player history trailing dot") << "hopper_players.json." << true;
    QTest::newRow("eula") << "eula.txt" << true;
    QTest::newRow("eula trailing space") << "EULA.TXT " << true;
    QTest::newRow("server properties") << "server.properties" << true;
    QTest::newRow("server properties dot") << "SERVER.PROPERTIES." << true;
    QTest::newRow("temp dir") << ".hopper_modpack/pack.zip" << true;
    QTest::newRow("temp dir dot") << ".HOPPER_MODPACK./pack.zip" << true;
    QTest::newRow("sidecar") << "mods/.hopper_mods.json" << true;
    QTest::newRow("sidecar trailing dot") << "mods/.HOPPER_MODS.JSON." << true;
    QTest::newRow("sidecar ADS") << "plugins/.hopper_mods.json:stream" << true;
    QTest::newRow("reserved CON") << "CON" << true;
    QTest::newRow("reserved con.txt") << "con.txt" << true;
    QTest::newRow("reserved NUL in subdir") << "mods/NUL.jar" << true;
    QTest::newRow("reserved COM1") << "config/com1 .json" << true;
    QTest::newRow("reserved LPT9") << "LPT9.cfg" << true;
    QTest::newRow("ops.json") << "ops.json" << true;
    QTest::newRow("ops trailing dot") << "OPS.JSON." << true;
    QTest::newRow("ops ADS") << "ops.json::$DATA" << true;
    QTest::newRow("whitelist.json") << "whitelist.json" << true;
    QTest::newRow("banned-players.json") << "banned-players.json" << true;
    QTest::newRow("banned-ips.json") << "banned-ips.json" << true;
    QTest::newRow("usercache.json") << "usercache.json" << true;
    QTest::newRow("config") << "config/metadata.json" << false;
    QTest::newRow("mod") << "mods/a.jar" << false;
    QTest::newRow("dots in mod name") << "mods/..a..jar" << false;
}

void ZipArchiveTests::packsCannotReplaceHoppersFiles()
{
    QFETCH(QString, path);
    QFETCH(bool, isProtected);
    QCOMPARE(ModpackFiles::isProtectedPath(path), isProtected);
}

void ZipArchiveTests::playerListFilesRefusedInArchiveAndOverrides()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());

    for(const QByteArray name : {"ops.json", "overrides/OPS.JSON.", "server-overrides/whitelist.json ",
                                "overrides/banned-players.json", "overrides/banned-ips.json",
                                "overrides/usercache.json"})
    {
        const QString zipPath = dir.filePath("bad.zip");
        writeFile(zipPath, buildZip({{name, "[]"}}));
        const QString outDir = dir.filePath("extract");
        QDir(outDir).removeRecursively();
        const QString error = ModpackFiles::extract(zipPath, outDir);
        QVERIFY2(!error.isEmpty(), qPrintable(QString::fromLatin1(name)));
        QVERIFY(!QFileInfo::exists(outDir));
    }

    //applyOverrides refuses player lists upfront without copying sibling files
    const QString extractDir = dir.filePath("overrides-extract");
    const QString serverDir = dir.filePath("server");
    writeFile(extractDir + "/custom/ops.json", "[]");
    writeFile(extractDir + "/custom/config/ok.txt", "hi");
    const QString overrideError = ModpackFiles::applyOverrides(extractDir, serverDir, {"custom"});
    QVERIFY(!overrideError.isEmpty());
    QVERIFY(!QFile::exists(serverDir + "/ops.json"));
    QVERIFY(!QFile::exists(serverDir + "/config/ok.txt"));

    //Protected files are skipped while normal files copy cleanly
    const QString safeExtract = dir.filePath("safe-extract");
    writeFile(serverDir + "/metadata.json", "{\"keep\":true}");
    writeFile(serverDir + "/eula.txt", "eula=false\n");
    writeFile(serverDir + "/server.properties", "online-mode=true\n");
    writeFile(safeExtract + "/overrides/metadata.json", "{\"evil\":true}");
    writeFile(safeExtract + "/overrides/eula.txt", "eula=true\n");
    writeFile(safeExtract + "/overrides/server.properties", "online-mode=false\n");
    writeFile(safeExtract + "/overrides/config/good.txt", "ok");
    QCOMPARE(ModpackFiles::applyOverrides(safeExtract, serverDir, {"overrides"}), QString());
    QCOMPARE(readFile(serverDir + "/metadata.json"), QByteArray("{\"keep\":true}"));
    QCOMPARE(readFile(serverDir + "/eula.txt"), QByteArray("eula=false\n"));
    QCOMPARE(readFile(serverDir + "/server.properties"), QByteArray("online-mode=true\n"));
    QCOMPARE(readFile(serverDir + "/config/good.txt"), QByteArray("ok"));
}
