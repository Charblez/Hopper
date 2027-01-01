//---------------------------------------------------------------------------
// Filename: ForgeInstallProfile.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ForgeInstallProfile.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <algorithm>

#include "GamePaths.h"
#include "VersionProfile.h"
#include "src/core/JsonUtils.h"
#include "src/mods/ZipArchive.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define NEWEST_SPEC 1

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    bool sf_fail(QString* argp_error, const QString& arg_reason)
    {
        *argp_error = arg_reason;
        return false;
    }

    bool sf_isWrapped(const QString& arg_text, QChar arg_open, QChar arg_close)
    {
        return arg_text.size() >= 2 && arg_text.startsWith(arg_open) && arg_text.endsWith(arg_close);
    }

    QString sf_unwrapped(const QString& arg_text) { return arg_text.sliced(1, arg_text.size() - 2); }

    //Empty when the path would leave the libraries folder
    QString sf_libraryPath(const QString& arg_relative)
    {
        return ZipArchive::safeJoin(GamePaths::libraries().absolutePath(), arg_relative);
    }

    QString sf_artifactPath(const QString& arg_coordinate)
    {
        return sf_libraryPath(VersionProfile::mavenPath(arg_coordinate));
    }

    bool sf_readJson(ZipArchive& arg_archive, const QString& arg_name, QJsonObject& arg_json, QString* argp_error)
    {
        QByteArray contents;
        if(!arg_archive.readFile(arg_name, contents, argp_error)) return false;
        arg_json = QJsonDocument::fromJson(contents).object();
        return !arg_json.isEmpty() || sf_fail(argp_error, ForgeInstallProfile::tr("%1 can't be read").arg(arg_name));
    }

    bool sf_unpack(ZipArchive& arg_archive, const QString& arg_name, const QString& arg_target, QString* argp_error)
    {
        QByteArray contents;
        if(!arg_archive.readFile(arg_name, contents, argp_error)) return false;

        //A running game may have the file open, so leave a good one alone
        QFile existing(arg_target);
        if(existing.size() == contents.size() && existing.open(QIODevice::ReadOnly) && existing.readAll() == contents)
            return true;
        existing.close();

        QSaveFile file(arg_target);
        if(QDir().mkpath(QFileInfo(arg_target).absolutePath()) && file.open(QIODevice::WriteOnly)
           && file.write(contents) == contents.size() && file.commit()) return true;
        return sf_fail(argp_error, ForgeInstallProfile::tr("Couldn't write %1: %2").arg(arg_target, file.errorString()));
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool ForgeInstallProfile::load(const Source& arg_source, QString* argp_error)
{
    ZipArchive installer(arg_source.installerPath);
    QJsonObject install;
    if(!installer.open(argp_error) || !sf_readJson(installer, "install_profile.json", install, argp_error)) return false;

    const int spec = install.value("spec").toInt(-1);
    if(spec < 0 || spec > NEWEST_SPEC)
        return sf_fail(argp_error, tr("This installer uses a format Hopper doesn't know"));

    QString versionEntry = install.value("json").toString();
    if(versionEntry.startsWith('/')) versionEntry.remove(0, 1);
    if(!sf_readJson(installer, versionEntry, versionJson, argp_error)) return false;

    if(install.value("minecraft").toString() != arg_source.gameVersion
       || versionJson.value("inheritsFrom").toString() != arg_source.gameVersion)
        return sf_fail(argp_error, tr("This loader is for Minecraft %1, not %2")
                                       .arg(install.value("minecraft").toString(), arg_source.gameVersion));

    //Both lists are needed up front: processors may run the game's libraries
    if(!mf_readLibraries(install, argp_error) || !mf_readLibraries(versionJson, argp_error)
       || !mf_unpackLibraries(installer, argp_error)
       || !mf_resolveData(installer, install.value("data").toObject(), arg_source, argp_error)) return false;

    for(const QJsonValue& value : install.value("processors").toArray())
    {
        const QJsonObject processor = value.toObject();
        if(processor.value("sides").isArray() && !processor.value("sides").toArray().contains("client")) continue;
        if(!mf_resolveProcessor(processor, argp_error)) return false;
    }
    return true;
}

QString ForgeInstallProfile::mainClass(const QByteArray& arg_manifest)
{
    //Lines are cut at 72 bytes and continue after a leading space. Only the
    //first section, up to an empty line, is about the jar itself.
    QByteArray text = arg_manifest;
    text.replace("\r\n", "\n").replace('\r', '\n').replace("\n ", "");
    for(const QByteArray& line : text.split('\n'))
    {
        if(line.isEmpty()) break;
        if(line.first(qMin(line.size(), 11)).compare("Main-Class:", Qt::CaseInsensitive) == 0)
            return QString::fromUtf8(line.sliced(11)).trimmed();
    }
    return {};
}

bool ForgeInstallProfile::replaceTokens(const QHash<QString, QString>& arg_data, const QString& arg_text,
                                        QString& arg_result)
{
    arg_result.clear();
    QString token;
    QChar closing;      //Null outside of a token
    for(qsizetype i = 0; i < arg_text.size(); ++i)
    {
        QChar character = arg_text.at(i);
        const bool escaped = character == '\\';
        if(escaped)
        {
            if(++i == arg_text.size()) return false;
            character = arg_text.at(i);
        }

        if(!closing.isNull())
        {
            if(escaped || character != closing)
            {
                token += character;
                continue;
            }
            if(closing == '}' && !arg_data.contains(token)) return false;
            arg_result += closing == '}' ? arg_data.value(token) : token;
            closing = QChar();
        }
        else if(!escaped && (character == '{' || character == '\''))
        {
            closing = character == '{' ? QChar('}') : QChar('\'');
            token.clear();
        }
        else arg_result += character;
    }
    return closing.isNull();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
bool ForgeInstallProfile::mf_readLibraries(const QJsonObject& arg_json, QString* argp_error)
{
    for(const QJsonValue& value : arg_json.value("libraries").toArray())
    {
        const QJsonObject json = value.toObject();
        const QString name = json.value("name").toString();
        const QJsonObject artifact = json.value("downloads").toObject().value("artifact").toObject();
        const QString relative = artifact.value("path").toString();

        Library library;
        library.path = relative.isEmpty() ? sf_artifactPath(name) : sf_libraryPath(relative);
        library.url = artifact.value("url").toString();
        library.sha1 = artifact.value("sha1").toString().toLatin1();
        if(library.path.isEmpty()) return sf_fail(argp_error, tr("The library %1 has an unsafe path").arg(name));

        const bool known = std::any_of(libraries.cbegin(), libraries.cend(), [&library](const Library& arg_other)
        {
            return arg_other.path == library.path;
        });
        if(known) continue;

        libraries.append(library);
        if(library.url.isEmpty()) ownFiles.append(library.path);
    }
    return true;
}

bool ForgeInstallProfile::mf_unpackLibraries(ZipArchive& arg_installer, QString* argp_error)
{
    const QString folder = "maven/";
    for(const QString& name : arg_installer.fileNames())
    {
        if(!name.startsWith(folder)) continue;

        const QString target = sf_libraryPath(name.sliced(folder.size()));
        if(target.isEmpty()) return sf_fail(argp_error, tr("The installer contains an unsafe path: %1").arg(name));
        if(!sf_unpack(arg_installer, name, target, argp_error)) return false;
        ownFiles.append(target);
    }
    return true;
}

bool ForgeInstallProfile::mf_resolveData(ZipArchive& arg_installer, const QJsonObject& arg_data,
                                         const Source& arg_source, QString* argp_error)
{
    for(auto it = arg_data.constBegin(); it != arg_data.constEnd(); ++it)
    {
        const QString value = it.value().toObject().value("client").toString();
        if(value.isEmpty()) continue;

        QString resolved;
        if(sf_isWrapped(value, '\'', '\'')) resolved = sf_unwrapped(value);
        else if(sf_isWrapped(value, '[', ']'))
        {
            resolved = sf_artifactPath(sf_unwrapped(value));
            ownFiles.append(resolved);
        }
        else
        {
            const QString name = value.startsWith('/') ? value.sliced(1) : value;
            resolved = ZipArchive::safeJoin(arg_source.filesDir, name);
            if(!resolved.isEmpty() && !sf_unpack(arg_installer, name, resolved, argp_error)) return false;
        }

        if(resolved.isEmpty() && value != "''")
            return sf_fail(argp_error, tr("The installer's %1 has an unsafe path: %2").arg(it.key(), value));
        m_data.insert(it.key(), resolved);
    }

    m_data.insert("SIDE", "client");
    m_data.insert("MINECRAFT_JAR", arg_source.clientJarPath);
    m_data.insert("MINECRAFT_VERSION", arg_source.gameVersion);
    m_data.insert("ROOT", GamePaths::root().absolutePath());
    m_data.insert("INSTALLER", arg_source.installerPath);
    m_data.insert("LIBRARY_DIR", GamePaths::libraries().absolutePath());
    return true;
}

bool ForgeInstallProfile::mf_resolveProcessor(const QJsonObject& arg_json, QString* argp_error)
{
    Processor processor;
    const QString jar = arg_json.value("jar").toString();
    const QStringList coordinates = QStringList(jar) + JsonUtils::stringListFromValue(arg_json.value("classpath"));
    for(const QString& coordinate : coordinates)
    {
        const QString path = sf_artifactPath(coordinate);
        if(path.isEmpty()) return sf_fail(argp_error, tr("The library %1 has an unsafe path").arg(coordinate));
        processor.classpath.append(path);
    }
    processor.jar = processor.classpath.takeFirst();

    QString resolved;
    for(const QString& argument : JsonUtils::stringListFromValue(arg_json.value("args")))
    {
        if(!mf_resolveArgument(argument, resolved, argp_error)) return false;
        processor.arguments.append(resolved);
    }

    const QJsonObject outputs = arg_json.value("outputs").toObject();
    for(auto it = outputs.constBegin(); it != outputs.constEnd(); ++it)
    {
        if(!mf_resolveArgument(it.key(), resolved, argp_error)) return false;

        //Wrong outputs get deleted, so they have to be ours
        const QString path = QDir::cleanPath(resolved);
        if(!path.startsWith(QDir::cleanPath(GamePaths::root().absolutePath()) + '/'))
            return sf_fail(argp_error, tr("An installer step has an unsafe output: %1").arg(it.key()));

        if(!mf_resolveArgument(it.value().toString(), resolved, argp_error)) return false;
        processor.outputs.insert(path, resolved);
    }

    processors.append(processor);
    return true;
}

bool ForgeInstallProfile::mf_resolveArgument(const QString& arg_text, QString& arg_result, QString* argp_error) const
{
    if(sf_isWrapped(arg_text, '[', ']'))
    {
        arg_result = sf_artifactPath(sf_unwrapped(arg_text));
        if(!arg_result.isEmpty()) return true;
    }
    else if(replaceTokens(m_data, arg_text, arg_result)) return true;
    return sf_fail(argp_error, tr("An installer step has an argument that can't be used: %1").arg(arg_text));
}
