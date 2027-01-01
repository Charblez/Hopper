//---------------------------------------------------------------------------
// Filename: ForgeLoaderInstaller.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ForgeLoaderInstaller.h"
//---------------------------------------------------------------------------

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QUrl>

#include "GamePaths.h"
#include "LoaderInstallSteps.h"
#include "src/core/Logging.h"
#include "src/flavor/MavenMetadata.h"
#include "src/forge/ForgeManifestHandler.h"
#include "src/mods/ZipArchive.h"
#include "src/neoforge/NeoForgeManifestHandler.h"
#include "src/version/VersionUtils.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define OLDEST_MINECRAFT "1.20.1"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    bool sf_hasSha1(const QString& arg_path, const QByteArray& arg_sha1)
    {
        QFile file(arg_path);
        QCryptographicHash hash(QCryptographicHash::Sha1);
        return file.open(QIODevice::ReadOnly) && hash.addData(&file)
               && hash.result().toHex().compare(arg_sha1, Qt::CaseInsensitive) == 0;
    }

    //First output that is missing or wrong, empty when all are as expected
    QString sf_badOutput(const ForgeInstallProfile::Processor& arg_processor)
    {
        for(auto it = arg_processor.outputs.cbegin(); it != arg_processor.outputs.cend(); ++it)
        {
            if(!sf_hasSha1(it.key(), it.value().toLatin1())) return it.key();
        }
        return {};
    }
}

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ForgeLoaderInstaller::ForgeLoaderInstaller(FlavorInfo::eFlavors arg_flavor, QObject* argp_parent)
    : SteppedLoaderInstaller_Base(arg_flavor == FlavorInfo::FORGE ? "Forge" : "NeoForge", argp_parent),
      m_flavor(arg_flavor) {}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
void ForgeLoaderInstaller::mf_start()
{
    if(!VersionUtils::isAtLeast(m_request.gameVersion, OLDEST_MINECRAFT))
    {
        mp_steps->fail(tr("Hopper supports %1 clients from Minecraft %2. Choose a newer Minecraft version.")
                           .arg(m_displayName, OLDEST_MINECRAFT));
        return;
    }
    if(!m_loaderVersion.isEmpty())
    {
        mf_fetchInstaller();
        return;
    }

    emit statusChanged(tr("Finding %1 for Minecraft %2").arg(m_displayName, m_request.gameVersion));
    mp_steps->fetch(mf_mavenUrl() + "maven-metadata.xml", [this](const QByteArray& arg_data)
    {
        QStringList artifacts;
        QString error;
        if(!MavenMetadata::versions(arg_data, artifacts, error))
        {
            mp_steps->fail(tr("%1. Try again later.").arg(error));
            return;
        }

        const QString loader = mf_latestLoader(artifacts);
        if(loader.isEmpty())
        {
            mp_steps->fail(tr("There is no %1 for Minecraft %2. Choose another Minecraft version.")
                               .arg(m_displayName, m_request.gameVersion));
            return;
        }
        if(!mf_useLoader(loader)) mf_fetchInstaller();
    });
}

QString ForgeLoaderInstaller::mf_folderName(const QString& arg_loaderVersion) const
{
    //Both loaders' versions already stand for one game version
    return m_displayName.toLower() + "-" + arg_loaderVersion;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QString ForgeLoaderInstaller::mf_mavenUrl() const
{
    return mf_baseUrl(m_flavor == FlavorInfo::FORGE ? ForgeManifestHandler::mavenBaseUrl()
                                                    : NeoForgeManifestHandler::mavenBaseUrl());
}

QString ForgeLoaderInstaller::mf_latestLoader(const QStringList& arg_artifacts) const
{
    if(m_flavor == FlavorInfo::FORGE)
        return ForgeManifestHandler::artifactsFor(arg_artifacts, m_request.gameVersion).value(0);

    //Prefer a stable loader; new Minecraft versions may only have betas
    const QStringList loaders = NeoForgeManifestHandler::loadersFor(arg_artifacts, m_request.gameVersion);
    for(const QString& loader : loaders)
    {
        if(!loader.contains('-')) return loader;
    }
    return loaders.value(0);
}

QDir ForgeLoaderInstaller::mf_workDir() const { return QDir(mf_dir().filePath("install")); }
QString ForgeLoaderInstaller::mf_installerPath() const { return mf_workDir().absoluteFilePath("installer.jar"); }

void ForgeLoaderInstaller::mf_fetchInstaller()
{
    emit statusChanged(tr("Downloading the %1 %2 installer").arg(m_displayName, m_loaderVersion));

    const QString version = QUrl::toPercentEncoding(m_loaderVersion);
    const QString url = mf_mavenUrl() + version + "/" + m_displayName.toLower() + "-" + version + "-installer.jar";
    mp_steps->fetch(url + ".sha1", [this, url](const QByteArray& arg_data)
    {
        static const QRegularExpression pattern("\\A[0-9a-fA-F]{40}\\b");
        const QByteArray sha1 = pattern.match(QString::fromLatin1(arg_data.trimmed())).captured().toLatin1();
        if(sha1.isEmpty())
        {
            mp_steps->fail(tr("The installer's checksum can't be read. Try again later."));
            return;
        }

        const auto read = [this]() { mf_readInstaller(); };
        if(sf_hasSha1(mf_installerPath(), sha1)) read();
        else mp_steps->downloadFile(url, mf_installerPath(), sha1, read);
    });
}

void ForgeLoaderInstaller::mf_readInstaller()
{
    ForgeInstallProfile::Source source;
    source.gameVersion = m_request.gameVersion;
    source.clientJarPath = QFileInfo(m_request.clientJarPath).absoluteFilePath();
    source.installerPath = mf_installerPath();
    source.filesDir = mf_workDir().absoluteFilePath("files");

    QString error;
    m_profile = {};
    m_library = 0;
    m_processor = 0;
    if(!m_profile.load(source, &error))
    {
        mp_steps->fail(tr("%1. Choose another loader version.").arg(error));
        return;
    }
    emit statusChanged(tr("Downloading %1 libraries").arg(m_displayName));
    mf_nextLibrary();
}

void ForgeLoaderInstaller::mf_nextLibrary()
{
    if(m_library == m_profile.libraries.size())
    {
        mf_nextProcessor();
        return;
    }

    const ForgeInstallProfile::Library& library = m_profile.libraries.at(m_library);
    const auto next = [this]()
    {
        mf_stepDone(m_library);
        mp_steps->later([this]() { mf_nextLibrary(); });
    };

    const bool present = library.sha1.isEmpty() ? QFile::exists(library.path) : sf_hasSha1(library.path, library.sha1);
    if(library.url.isEmpty() || present) next();
    else mp_steps->downloadFile(library.url, library.path, library.sha1, next);
}

void ForgeLoaderInstaller::mf_nextProcessor()
{
    if(m_processor == m_profile.processors.size())
    {
        mf_finishInstall();
        return;
    }

    const ForgeInstallProfile::Processor& processor = m_profile.processors.at(m_processor);
    emit statusChanged(tr("Building %1 (%2 of %3)").arg(m_displayName).arg(m_processor + 1)
                           .arg(m_profile.processors.size()));
    if(processor.outputs.isEmpty() || !sf_badOutput(processor).isEmpty())
    {
        mf_runProcessor(processor);
        return;
    }
    mf_stepDone(m_processor);
    mp_steps->later([this]() { mf_nextProcessor(); });
}

void ForgeLoaderInstaller::mf_runProcessor(const ForgeInstallProfile::Processor& arg_processor)
{
    const QStringList classpath = QStringList(arg_processor.jar) + arg_processor.classpath;
    for(const QString& path : classpath)
    {
        if(QFile::exists(path)) continue;
        mp_steps->fail(tr("The installer needs %1, which it doesn't provide. Choose another loader version.")
                           .arg(QFileInfo(path).fileName()));
        return;
    }

    const QString name = QFileInfo(arg_processor.jar).fileName();
    ZipArchive jar(arg_processor.jar);
    QByteArray manifest;
    QString error;
    if(!jar.open(&error) || !jar.readFile("META-INF/MANIFEST.MF", manifest, &error))
    {
        mp_steps->fail(tr("%1 can't be run: %2. Choose another loader version.").arg(name, error));
        return;
    }
    const QString mainClass = ForgeInstallProfile::mainClass(manifest);
    if(mainClass.isEmpty())
    {
        mp_steps->fail(tr("%1 can't be run because it names no main class. Choose another loader version.").arg(name));
        return;
    }

    //A wrong output left behind could be mistaken for a fresh one
    for(auto it = arg_processor.outputs.cbegin(); it != arg_processor.outputs.cend(); ++it)
    {
        if(!sf_hasSha1(it.key(), it.value().toLatin1())) QFile::remove(it.key());
    }

    const QStringList arguments = QStringList{"-cp", classpath.join(QDir::listSeparator()), mainClass}
                                  + arg_processor.arguments;
    mp_steps->runJava(arguments, mf_workDir().absolutePath(), [this, name](int arg_exitCode)
    {
        const QString output = mp_steps->javaOutputTail();
        if(arg_exitCode != 0)
        {
            mp_steps->fail(tr("%1 stopped with code %2. Check your connection and the client's Java, then try again.%3")
                               .arg(name).arg(arg_exitCode).arg(output));
            return;
        }

        const QString bad = sf_badOutput(m_profile.processors.at(m_processor));
        if(!bad.isEmpty())
        {
            QFile::remove(bad);
            mp_steps->fail(tr("%1 didn't produce a correct %2. Try again, or choose another loader version.%3")
                               .arg(name, QFileInfo(bad).fileName(), output));
            return;
        }
        mf_stepDone(m_processor);
        mf_nextProcessor();
    });
}

void ForgeLoaderInstaller::mf_finishInstall()
{
    for(const ForgeInstallProfile::Library& library : std::as_const(m_profile.libraries))
    {
        if(QFile::exists(library.path)) continue;
        mp_steps->fail(tr("The installer didn't provide %1. Choose another loader version.")
                           .arg(QFileInfo(library.path).fileName()));
        return;
    }

    //Not every data entry is a file the client side makes
    QStringList files;
    for(const QString& path : std::as_const(m_profile.ownFiles))
    {
        if(QFile::exists(path)) files.append(GamePaths::libraries().relativeFilePath(path));
    }
    files.removeDuplicates();

    if(!mf_workDir().removeRecursively())
        qCWarning(CORE) << "Couldn't remove installer files in" << mf_workDir().absolutePath();
    mf_complete(m_profile.versionJson, files);
}

void ForgeLoaderInstaller::mf_stepDone(int& arg_index)
{
    ++arg_index;
    emit progress(m_library + m_processor, m_profile.libraries.size() + m_profile.processors.size());
}
