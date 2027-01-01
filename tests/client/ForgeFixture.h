//---------------------------------------------------------------------------
// Filename: ForgeFixture.h
// Author: Charles Bassani
// Description: A made-up NeoForge-like loader on a local maven, installed into
//              a temporary folder with clientTests itself as Java
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <memory>

#include "src/client/LoaderInstaller_Base.h"
#include "tests/support/FakeHttpServer.h"
#include "tests/support/ZipBuilder.h"

//---------------------------------------------------------------------------
// Constants
//---------------------------------------------------------------------------
inline const QString FORGE_TEST_LOADER = "21.1.77";

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
//A NeoForge-like loader: a step with a known output, one that only logs,
//one for servers, and one turning a bundled patch into the client
struct ForgeFixture
{
    ForgeFixture();

    void create(FlavorInfo::eFlavors flavor);
    static QJsonObject step(const QStringList& arguments, const QJsonObject& outputs = {}, const QStringList& sides = {});
    static void append(QJsonObject& json, const QString& key, const QJsonValue& value);
    void addLibrary(QJsonObject& json, const QString& name, const QByteArray& contents);
    void addOwnLibrary(const QString& name, const QString& path);
    void setData(const QString& key, const QString& value);
    void publish(const QString& artifact = "neoforge", const QString& loader = FORGE_TEST_LOADER);
    LoaderInstallRequest request(const QString& loader = FORGE_TEST_LOADER) const;
    QString library(const QString& path) const;
    QStringList steps() const;
    QString reason() const;
    static QByteArray sha1(const QByteArray& data);    //Hex

    QTemporaryDir folder;
    FakeHttpServer server;
    QString clientJar;
    QString installerUrl;
    QStringList libraryUrls;
    QJsonObject install;
    QJsonObject version;
    QList<ZipBuilderEntry> files;
    std::unique_ptr<LoaderInstaller_Base> installer;
    std::unique_ptr<QSignalSpy> installed;
    std::unique_ptr<QSignalSpy> failed;
};
