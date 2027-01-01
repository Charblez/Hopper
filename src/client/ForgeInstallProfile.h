//---------------------------------------------------------------------------
// Filename: ForgeInstallProfile.h
// Author: Charles Bassani
// Description: The client side of a Forge or NeoForge installer jar, with
//              every path and placeholder resolved
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QCoreApplication>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class ZipArchive;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ForgeInstallProfile
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_DECLARE_TR_FUNCTIONS(ForgeInstallProfile)

public:
    //-----------------------------------------------------------------------
    // Public Types
    //-----------------------------------------------------------------------
    struct Source
    {
        QString gameVersion;
        QString clientJarPath;
        QString installerPath;
        QString filesDir;       //Takes the data files the processors read
    };

    struct Library
    {
        QString path;       //Absolute
        QString url;        //Empty when bundled or made by a processor
        QByteArray sha1;    //Hex, empty when unknown
    };

    struct Processor
    {
        QString jar;
        QStringList classpath;          //Without the jar
        QStringList arguments;
        QMap<QString, QString> outputs; //Absolute path to SHA-1
    };

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Reads the installer and unpacks its bundled libraries and data files.
    //False with a reason when it can't be used or a path leaves its folder.
    bool load(const Source& arg_source, QString* argp_error);

    //Value of Main-Class in a jar's manifest, empty when it has none
    static QString mainClass(const QByteArray& arg_manifest);

    //Replaces {KEY}, unquotes 'text' and drops backslash escapes, as the
    //installers do. False for an unknown key or unfinished pattern.
    static bool replaceTokens(const QHash<QString, QString>& arg_data, const QString& arg_text, QString& arg_result);

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    QJsonObject versionJson;
    QList<Library> libraries;       //Each path once
    QList<Processor> processors;    //In the order they must run
    QStringList ownFiles;           //Absolute libraries the install may provide itself

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    bool mf_readLibraries(const QJsonObject& arg_json, QString* argp_error);
    bool mf_unpackLibraries(ZipArchive& arg_installer, QString* argp_error);
    bool mf_resolveData(ZipArchive& arg_installer, const QJsonObject& arg_data,
                        const Source& arg_source, QString* argp_error);
    bool mf_resolveProcessor(const QJsonObject& arg_json, QString* argp_error);
    bool mf_resolveArgument(const QString& arg_text, QString& arg_result, QString* argp_error) const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QHash<QString, QString> m_data;
};
