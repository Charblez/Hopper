//---------------------------------------------------------------------------
// Filename: JavaRuntimeInstaller.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JavaRuntimeInstaller.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSysInfo>

#include "GamePaths.h"
#include "../java/JavaRuntimeManager.h"
#include "../mods/ZipArchive.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define RUNTIME_LIST_URL "https://piston-meta.mojang.com/v1/products/java-runtime/2ec0cc96c44e5a76b9c8b7c39df7210883d12871/all.json"
#define LIST_FILE "all.json"

//Written last, so an interrupted install isn't mistaken for a working one
#define COMPLETE_MARKER ".hopper-complete"

#if defined(Q_OS_WIN)
#define JAVA_PATH "bin/javaw.exe"
#elif defined(Q_OS_MACOS)
#define JAVA_PATH "jre.bundle/Contents/Home/bin/java"
#else
#define JAVA_PATH "bin/java"
#endif

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QString s_listUrl;

    QJsonObject sf_readObject(const QString& arg_path)
    {
        QFile file(arg_path);
        return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
    }

    //Whether a link at arg_path pointing at arg_target stays inside arg_root
    bool sf_linkStaysInside(const QString& arg_root, const QString& arg_path, const QString& arg_target)
    {
        if(arg_target.isEmpty() || QDir::isAbsolutePath(arg_target)) return false;
        const QString resolved = QDir::cleanPath(QFileInfo(arg_path).path() + '/' + arg_target);
        return resolved.startsWith(QDir::cleanPath(arg_root) + '/');
    }
}

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
JavaRuntimeInstaller::JavaRuntimeInstaller(QObject* argp_parent) : QObject(argp_parent)
{
    QObject::connect(&m_downloader, &GameFileDownloader::finished, this, &JavaRuntimeInstaller::mf_onDownloaded);
    QObject::connect(&m_downloader, &GameFileDownloader::failed, this, &JavaRuntimeInstaller::failed);
    QObject::connect(&m_downloader, &GameFileDownloader::progress, this, &JavaRuntimeInstaller::progress);
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void JavaRuntimeInstaller::start(const QString& arg_component, int arg_major)
{
    cancel();
    m_component = arg_component;
    m_major = arg_major;
    m_root = ZipArchive::safeJoin(GamePaths::runtimes().path(), arg_component);
    if(m_root.isEmpty())
    {
        mf_fail(tr("The game names an invalid Java runtime: %1").arg(arg_component));
        return;
    }

    if(QFileInfo::exists(m_root + "/" COMPLETE_MARKER) && QFileInfo::exists(mf_javaPath()))
    {
        emit finished(mf_javaPath());
        return;
    }
    if(platform().isEmpty())
    {
        mf_useInstalledJava();
        return;
    }

    //The list has no hash to tell whether an old copy is still current
    const QString listPath = GamePaths::runtimes().filePath(LIST_FILE);
    QFile::remove(listPath);
    m_step = eStep::LIST;
    m_downloader.start({{s_listUrl.isEmpty() ? QString(RUNTIME_LIST_URL) : s_listUrl, listPath, {}, -1}});
}

void JavaRuntimeInstaller::cancel()
{
    m_downloader.cancel();
    QObject::disconnect(m_scan);
}

QString JavaRuntimeInstaller::platform()
{
    const QString cpu = QSysInfo::currentCpuArchitecture();
#if defined(Q_OS_WIN)
    if(cpu == "arm64") return "windows-arm64";
    return cpu == "i386" ? "windows-x86" : "windows-x64";
#elif defined(Q_OS_MACOS)
    return cpu == "arm64" ? "mac-os-arm64" : "mac-os";
#else
    if(cpu == "x86_64") return "linux";
    return cpu == "i386" ? "linux-i386" : "";
#endif
}

QJsonObject JavaRuntimeInstaller::findRuntime(const QJsonObject& arg_list, const QString& arg_platform,
                                              const QString& arg_component)
{
    QStringList platforms = {arg_platform};
    if(arg_platform == "windows-arm64") platforms.append("windows-x64");
    if(arg_platform == "mac-os-arm64") platforms.append("mac-os");

    for(const QString& name : std::as_const(platforms))
    {
        const QJsonArray runtimes = arg_list.value(name).toObject().value(arg_component).toArray();
        const QJsonObject manifest = runtimes.at(0).toObject().value("manifest").toObject();
        if(!manifest.isEmpty()) return manifest;
    }
    return {};
}

void JavaRuntimeInstaller::setListUrl(const QString& arg_url) { s_listUrl = arg_url; }

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void JavaRuntimeInstaller::mf_onDownloaded()
{
    switch(m_step)
    {
        case eStep::LIST: mf_readList(); break;
        case eStep::MANIFEST: mf_readManifest(); break;
        case eStep::FILES: mf_complete(); break;
    }
}

void JavaRuntimeInstaller::mf_readList()
{
    const QJsonObject list = sf_readObject(GamePaths::runtimes().filePath(LIST_FILE));
    if(list.isEmpty())
    {
        mf_fail(tr("Mojang's list of Java runtimes can't be read. Try again later."));
        return;
    }

    const QJsonObject manifest = findRuntime(list, platform(), m_component);
    if(manifest.isEmpty())
    {
        mf_useInstalledJava();
        return;
    }

    m_step = eStep::MANIFEST;
    m_downloader.start({{manifest.value("url").toString(), m_root + ".json",
                         manifest.value("sha1").toString().toLatin1(), manifest.value("size").toInteger(-1)}});
}

void JavaRuntimeInstaller::mf_readManifest()
{
    m_files = sf_readObject(m_root + ".json").value("files").toObject();
    QList<GameFile> files;
    for(auto it = m_files.constBegin(); it != m_files.constEnd(); ++it)
    {
        const QJsonObject entry = it.value().toObject();
        const QString type = entry.value("type").toString();
        const QString path = ZipArchive::safeJoin(m_root, it.key());
        if(path.isEmpty() || (type == "link" && !sf_linkStaysInside(m_root, path, entry.value("target").toString())))
        {
            mf_fail(tr("The Java runtime contains an unsafe path: %1").arg(it.key()));
            return;
        }
        if(type != "file") continue;

        const QJsonObject raw = entry.value("downloads").toObject().value("raw").toObject();
        files.append({raw.value("url").toString(), path, raw.value("sha1").toString().toLatin1(),
                      raw.value("size").toInteger(-1)});
    }

    if(files.isEmpty())
    {
        mf_fail(tr("Mojang's Java %1 runtime can't be read. Try again later.").arg(m_major));
        return;
    }
    m_step = eStep::FILES;
    m_downloader.start(files);
}

void JavaRuntimeInstaller::mf_complete()
{
    for(auto it = m_files.constBegin(); it != m_files.constEnd(); ++it)
    {
        const QJsonObject entry = it.value().toObject();
        const QString type = entry.value("type").toString();
        const QString path = ZipArchive::safeJoin(m_root, it.key());

        bool done = true;
        if(type == "directory")
        {
            done = QDir().mkpath(path);
        }
        else if(type == "link")
        {
            QFile::remove(path);
            done = QDir().mkpath(QFileInfo(path).path()) && QFile::link(entry.value("target").toString(), path);
        }
        else if(entry.value("executable").toBool())
        {
            done = QFile::setPermissions(path, QFile::permissions(path) | QFile::ExeOwner | QFile::ExeUser
                                                   | QFile::ExeGroup | QFile::ExeOther);
        }

        if(!done)
        {
            mf_fail(tr("Couldn't set up %1. Check that Hopper may write there.").arg(QDir::toNativeSeparators(path)));
            return;
        }
    }

    if(!QFileInfo::exists(mf_javaPath()))
    {
        mf_fail(tr("The Java runtime from Mojang has no Java program for this system. "
                   "Choose a Java %1 in the client's settings.").arg(m_major));
        return;
    }

    QFile marker(m_root + "/" COMPLETE_MARKER);
    if(!marker.open(QIODevice::WriteOnly))
    {
        mf_fail(tr("Couldn't write %1. Check that Hopper may write there.")
                    .arg(QDir::toNativeSeparators(marker.fileName())));
        return;
    }
    marker.close();
    emit finished(mf_javaPath());
}

void JavaRuntimeInstaller::mf_useInstalledJava()
{
    JavaRuntimeManager& manager = JavaRuntimeManager::instance();
    for(const JavaRuntimeInfo& runtime : manager.runtimeListModel()->runtimes())
    {
        //Old versions break on newer Java, so only the exact one will do
        if(runtime.majorVersion != m_major) continue;
        QObject::disconnect(m_scan);
        emit finished(runtime.path);
        return;
    }

    //It may not have been looked for yet, or been installed since
    if(!m_scan)
    {
        m_scan = QObject::connect(&manager, &JavaRuntimeManager::scanningChanged, this, [this, &manager]()
        {
            if(!manager.scanning()) mf_useInstalledJava();
        });
        manager.rescan();
        return;
    }

    mf_fail(tr("Mojang has no Java %1 for this system. Install Java %1 and try again.").arg(m_major));
}

QString JavaRuntimeInstaller::mf_javaPath() const { return m_root + "/" JAVA_PATH; }

void JavaRuntimeInstaller::mf_fail(const QString& arg_reason)
{
    cancel();
    emit failed(arg_reason);
}
