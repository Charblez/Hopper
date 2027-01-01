//---------------------------------------------------------------------------
// Filename: VersionProfile.h
// Author: Charles Bassani
// Description: How to start one game version: Mojang's version file, or a mod
//              loader's merged over it
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ProfileFile
{
    QString path;       //Relative to the folder its kind lives in
    QString url;        //Empty when an installer already put the file there
    QByteArray sha1;    //Hex, empty when unknown
    qint64 size = -1;
};

struct VersionProfile
{
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Libraries whose rules don't match this system are left out
    static VersionProfile fromJson(const QJsonObject& arg_json);

    //A loader profile over the version it inherits from. Its main class wins,
    //arguments are added, and its libraries replace older copies of the same
    //group:artifact[:classifier].
    static VersionProfile merged(const VersionProfile& arg_base, const VersionProfile& arg_loader);

    //"group:artifact:version[:classifier][@ext]" as a path inside libraries
    static QString mavenPath(const QString& arg_coordinate);

    //Whether Mojang's allow/disallow rules match this system and the features
    static bool rulesAllow(const QJsonArray& arg_rules, const QStringList& arg_features = {});

    bool isValid() const;

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    struct Library
    {
        QString name;           //Maven coordinate
        ProfileFile file;       //Relative to the libraries folder
        bool natives = false;   //Unpacked into the natives folder, not put on the classpath
    };

    QString id;
    QString inheritsFrom;
    QString mainClass;
    QString type;               //"release", "snapshot", ...
    QJsonArray gameArguments;   //Strings and rule objects, as in Mojang's file
    QJsonArray jvmArguments;
    QList<Library> libraries;
    ProfileFile clientJar;      //path is "<id>/<id>.jar" inside versions
    QString assetIndexId;
    ProfileFile assetIndex;     //path is "indexes/<id>.json" inside assets
    ProfileFile loggingConfig;  //path is "log_configs/<id>" inside assets
    QString loggingArgument;
    QString javaComponent;      //Mojang's runtime, such as "java-runtime-delta"
    int javaMajor = -1;

    //The old single argument string repeats the base version's, so merging
    //replaces gameArguments instead of adding to them
    bool completeGameArguments = false;
};
