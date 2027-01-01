//---------------------------------------------------------------------------
// Filename: VersionProfile.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VersionProfile.h"
//---------------------------------------------------------------------------

#include <QRegularExpression>
#include <QSet>
#include <QSysInfo>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define DEFAULT_LIBRARY_URL "https://libraries.minecraft.net/"

//What Mojang's launcher runs versions with that name no runtime
#define LEGACY_JAVA_COMPONENT "jre-legacy"
#define LEGACY_JAVA_MAJOR 8

#if defined(Q_OS_WIN)
#define MOJANG_OS "windows"
#elif defined(Q_OS_MACOS)
#define MOJANG_OS "osx"
#else
#define MOJANG_OS "linux"
#endif

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    ProfileFile sf_file(const QJsonObject& arg_download, const QString& arg_path)
    {
        return {arg_path, arg_download.value("url").toString(), arg_download.value("sha1").toString().toLatin1(),
                arg_download.value("size").toInteger(-1)};
    }

    //What the game sees as Java's os.version
    QString sf_osVersion()
    {
#ifdef Q_OS_MACOS
        return QSysInfo::productVersion();
#else
        return QSysInfo::kernelVersion();
#endif
    }

    bool sf_osMatches(const QJsonObject& arg_os)
    {
        const QString name = arg_os.value("name").toString();
        if(!name.isEmpty() && name != MOJANG_OS) return false;

        const QString cpu = QSysInfo::currentCpuArchitecture();
        const QString arch = arg_os.value("arch").toString();
        if(!arch.isEmpty() && arch != (cpu == "i386" ? QString("x86") : cpu)) return false;

        const QString version = arg_os.value("version").toString();
        return version.isEmpty() || QRegularExpression(version).match(sf_osVersion()).hasMatch();
    }

    bool sf_featuresMatch(const QJsonObject& arg_wanted, const QStringList& arg_features)
    {
        for(auto it = arg_wanted.constBegin(); it != arg_wanted.constEnd(); ++it)
        {
            if(arg_features.contains(it.key()) != it.value().toBool()) return false;
        }
        return true;
    }

    //"group:artifact[:classifier]", so versions of one library compare equal
    QString sf_libraryKey(const QString& arg_coordinate)
    {
        QStringList parts = arg_coordinate.section('@', 0, 0).split(':');
        if(parts.size() > 2) parts.removeAt(2);
        return parts.join(':');
    }

    void sf_addLibraries(const QJsonObject& arg_library, QList<VersionProfile::Library>& arg_libraries)
    {
        const QString name = arg_library.value("name").toString();
        const bool hasDownloads = arg_library.contains("downloads");
        const QJsonObject downloads = arg_library.value("downloads").toObject();

        QString classifier = arg_library.value("natives").toObject().value(MOJANG_OS).toString();
        classifier.replace("${arch}", QString::number(QSysInfo::WordSize));

        auto add = [&](const QString& arg_name, const QJsonObject& arg_download, bool arg_natives)
        {
            const QString mavenPath = VersionProfile::mavenPath(arg_name);
            ProfileFile file;
            if(hasDownloads)
            {
                if(arg_download.isEmpty()) return;
                file = sf_file(arg_download, arg_download.value("path").toString(mavenPath));
            }
            else
            {
                //Only a maven repository, as Fabric and old loaders write it
                QString base = arg_library.value("url").toString(DEFAULT_LIBRARY_URL);
                if(!base.endsWith('/')) base.append('/');
                file = sf_file(arg_natives ? QJsonObject() : arg_library, mavenPath);
                file.url = base + mavenPath;
            }

            //Mojang lists some libraries again just to add their natives
            for(const VersionProfile::Library& known : std::as_const(arg_libraries))
            {
                if(known.file.path == file.path) return;
            }
            if(!file.path.isEmpty()) arg_libraries.append({arg_name, file, arg_natives});
        };

        //Without download details, a library with natives is nothing but those
        if(hasDownloads || !arg_library.contains("natives"))
            add(name, downloads.value("artifact").toObject(), false);
        if(!classifier.isEmpty())
            add(name + ':' + classifier, downloads.value("classifiers").toObject().value(classifier).toObject(), true);
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
VersionProfile VersionProfile::fromJson(const QJsonObject& arg_json)
{
    VersionProfile profile;
    profile.id = arg_json.value("id").toString();
    profile.inheritsFrom = arg_json.value("inheritsFrom").toString();
    profile.mainClass = arg_json.value("mainClass").toString();
    profile.type = arg_json.value("type").toString();

    const QString oldArguments = arg_json.value("minecraftArguments").toString();
    if(arg_json.contains("arguments"))
    {
        const QJsonObject arguments = arg_json.value("arguments").toObject();
        profile.gameArguments = arguments.value("game").toArray();
        profile.jvmArguments = arguments.value("jvm").toArray();
    }
    else if(!oldArguments.isEmpty())
    {
        profile.completeGameArguments = true;
        profile.gameArguments = QJsonArray::fromStringList(oldArguments.split(' ', Qt::SkipEmptyParts));
        profile.jvmArguments = {"-Djava.library.path=${natives_directory}", "-cp", "${classpath}"};
    }

    for(const QJsonValue& value : arg_json.value("libraries").toArray())
    {
        const QJsonObject library = value.toObject();
        if(rulesAllow(library.value("rules").toArray())) sf_addLibraries(library, profile.libraries);
    }

    const QJsonObject client = arg_json.value("downloads").toObject().value("client").toObject();
    if(!client.isEmpty()) profile.clientJar = sf_file(client, profile.id + '/' + profile.id + ".jar");

    const QJsonObject index = arg_json.value("assetIndex").toObject();
    profile.assetIndexId = index.value("id").toString(arg_json.value("assets").toString());
    if(!index.isEmpty()) profile.assetIndex = sf_file(index, "indexes/" + profile.assetIndexId + ".json");

    const QJsonObject logging = arg_json.value("logging").toObject().value("client").toObject();
    const QJsonObject loggingFile = logging.value("file").toObject();
    if(!loggingFile.isEmpty())
    {
        profile.loggingArgument = logging.value("argument").toString();
        profile.loggingConfig = sf_file(loggingFile, "log_configs/" + loggingFile.value("id").toString());
    }

    //A loader without one runs on its base version's Java
    const QJsonObject java = arg_json.value("javaVersion").toObject();
    if(!java.isEmpty() || profile.inheritsFrom.isEmpty())
    {
        profile.javaComponent = java.value("component").toString(LEGACY_JAVA_COMPONENT);
        profile.javaMajor = java.value("majorVersion").toInt(LEGACY_JAVA_MAJOR);
    }
    return profile;
}

VersionProfile VersionProfile::merged(const VersionProfile& arg_base, const VersionProfile& arg_loader)
{
    VersionProfile profile = arg_base;
    profile.id = arg_loader.id;
    if(!arg_loader.mainClass.isEmpty()) profile.mainClass = arg_loader.mainClass;
    if(!arg_loader.type.isEmpty()) profile.type = arg_loader.type;

    if(arg_loader.completeGameArguments)
    {
        profile.gameArguments = arg_loader.gameArguments;
    }
    else
    {
        for(const QJsonValue& argument : arg_loader.gameArguments) profile.gameArguments.append(argument);
        for(const QJsonValue& argument : arg_loader.jvmArguments) profile.jvmArguments.append(argument);
    }

    //Loader libraries come first, so their classes win on the classpath too
    QSet<QString> replaced;
    for(const Library& library : arg_loader.libraries) replaced.insert(sf_libraryKey(library.name));
    profile.libraries = arg_loader.libraries;
    for(const Library& library : arg_base.libraries)
    {
        if(!replaced.contains(sf_libraryKey(library.name))) profile.libraries.append(library);
    }

    if(!arg_loader.assetIndex.path.isEmpty())
    {
        profile.assetIndexId = arg_loader.assetIndexId;
        profile.assetIndex = arg_loader.assetIndex;
    }
    if(!arg_loader.loggingConfig.path.isEmpty())
    {
        profile.loggingArgument = arg_loader.loggingArgument;
        profile.loggingConfig = arg_loader.loggingConfig;
    }
    if(arg_loader.javaMajor > 0)
    {
        profile.javaComponent = arg_loader.javaComponent;
        profile.javaMajor = arg_loader.javaMajor;
    }
    return profile;
}

QString VersionProfile::mavenPath(const QString& arg_coordinate)
{
    const QString extension = arg_coordinate.contains('@') ? arg_coordinate.section('@', 1) : QString("jar");
    const QStringList parts = arg_coordinate.section('@', 0, 0).split(':');
    if(parts.size() < 3 || parts.size() > 4 || parts.contains(QString())) return {};

    QString group = parts[0];
    group.replace('.', '/');
    const QString file = QStringList(parts.mid(1)).join('-') + '.' + extension;
    return QStringList{group, parts[1], parts[2], file}.join('/');
}

bool VersionProfile::rulesAllow(const QJsonArray& arg_rules, const QStringList& arg_features)
{
    //The last matching rule decides, and a list nothing matches forbids
    bool allowed = arg_rules.isEmpty();
    for(const QJsonValue& value : arg_rules)
    {
        const QJsonObject rule = value.toObject();
        if(sf_osMatches(rule.value("os").toObject())
           && sf_featuresMatch(rule.value("features").toObject(), arg_features))
            allowed = rule.value("action").toString() == "allow";
    }
    return allowed;
}

bool VersionProfile::isValid() const { return !id.isEmpty() && !mainClass.isEmpty(); }
