//---------------------------------------------------------------------------
// Filename: ModManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModManager.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFile>

#include "CurseForgeApi.h"
#include "ModInstaller.h"
#include "ModMetadataEnricher.h"
#include "ModSidecar.h"
#include "ModSource.h"
#include "ModUpdateChecker.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModManager::ModManager(QObject* argp_parent)
    : QObject(argp_parent)
{
    mp_browserModel = new ModBrowserModel(this);
    mp_installedModel = new InstalledModsModel(this);
    mp_installer = new ModInstaller(mp_installedModel, this);
    mp_updateChecker = new ModUpdateChecker(mp_installedModel, this);
    mp_metadataEnricher = new ModMetadataEnricher(mp_installedModel, this);

    //One QML hookup covers browser errors too
    QObject::connect(mp_browserModel, &ModBrowserModel::errorOccurred, this, &ModManager::errorOccurred);
    QObject::connect(mp_installedModel, &InstalledModsModel::refreshed,
                     mp_metadataEnricher, &ModMetadataEnricher::schedule);

    QObject::connect(mp_installer, &ModInstaller::stateChanged, this, &ModManager::installStateChanged);
    QObject::connect(mp_installer, &ModInstaller::finished, this, &ModManager::installFinished);
    QObject::connect(mp_installer, &ModInstaller::modsChanged, this, &ModManager::modsChanged);
    QObject::connect(mp_installer, &ModInstaller::errorOccurred, this, &ModManager::errorOccurred);
    QObject::connect(mp_installer, &ModInstaller::projectInstallFailed, this, &ModManager::projectInstallFailed);
    QObject::connect(mp_installer, &ModInstaller::modpackInstalled, this, &ModManager::modpackInstalled);
    QObject::connect(mp_updateChecker, &ModUpdateChecker::checkingChanged, this, &ModManager::checkingUpdatesChanged);
    QObject::connect(mp_metadataEnricher, &ModMetadataEnricher::modsChanged, this, &ModManager::modsChanged);
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ModManager::installProject(const QString& arg_projectId,
                                const QString& arg_title,
                                const QString& arg_slug,
                                const QString& arg_iconUrl,
                                const QString& arg_description,
                                const QString& arg_author,
                                const QString& arg_source,
                                const QString& arg_websiteUrl)
{
    if(arg_projectId.isEmpty()) return;

    if(mp_installer->modpackActive())
    {
        emit projectInstallFailed(arg_projectId);
        emit errorOccurred(tr("Wait for the modpack install to finish"));
        return;
    }

    if(ModSource::isCurseForge(arg_source) && !CurseForgeApi::hasApiKey())
    {
        emit projectInstallFailed(arg_projectId);
        emit errorOccurred(tr("Add a CurseForge API key in Settings to download from CurseForge"));
        return;
    }

    ModResolveTask task;
    task.isProject = true;
    task.source = ModSource::normalized(arg_source);
    task.id = arg_projectId;
    task.projectId = arg_projectId;
    task.title = arg_title;
    task.slug = arg_slug;
    task.iconUrl = arg_iconUrl;
    task.description = arg_description;
    task.author = arg_author;
    task.websiteUrl = arg_websiteUrl;
    mp_installer->enqueue(task);
}

void ModManager::installModpack(const QString& arg_projectId, const QString& arg_title, const QString& arg_source)
{
    mp_installer->installModpack(arg_projectId, arg_title, arg_source);
}

void ModManager::setModEnabled(const QString& arg_fileName, bool arg_enabled)
{
    if(mf_serverBusy())
    {
        emit errorOccurred(tr("Stop the server before changing mods"));
        return;
    }

    const QString dir = mp_installedModel->contentDirPath();
    if(dir.isEmpty() || arg_fileName.isEmpty()) return;

    const QString baseName = ModSidecar::baseFileName(arg_fileName);
    const bool currentlyEnabled = baseName == arg_fileName;
    if(currentlyEnabled == arg_enabled) return;

    const QDir contentDir(dir);
    const QString newName = arg_enabled ? baseName : arg_fileName + ModSidecar::DISABLED_SUFFIX;
    if(!QFile::rename(contentDir.absoluteFilePath(arg_fileName), contentDir.absoluteFilePath(newName)))
    {
        emit errorOccurred(arg_enabled ? tr("Couldn't enable %1").arg(baseName)
                                       : tr("Couldn't disable %1").arg(baseName));
        return;
    }

    mp_installedModel->refresh();
    emit modsChanged();
}

void ModManager::deleteMod(const QString& arg_fileName)
{
    if(mf_serverBusy())
    {
        emit errorOccurred(tr("Stop the server before changing mods"));
        return;
    }

    const QString dir = mp_installedModel->contentDirPath();
    if(dir.isEmpty() || arg_fileName.isEmpty()) return;

    if(!QFile::remove(QDir(dir).absoluteFilePath(arg_fileName)))
    {
        emit errorOccurred(tr("Couldn't delete %1").arg(arg_fileName));
        return;
    }

    QString sidecarError;
    if(!ModSidecar::removeEntry(dir, ModSidecar::baseFileName(arg_fileName), &sidecarError))
        emit errorOccurred(sidecarError);
    mp_installedModel->refresh();
    emit modsChanged();
}

void ModManager::checkForUpdates()
{
    mp_updateChecker->start();
}

void ModManager::updateMod(const QString& arg_fileName)
{
    QVariantMap mod;
    const int rows = mp_installedModel->totalCount();
    for(int i = 0; i < rows; ++i)
    {
        const QVariantMap candidate = mp_installedModel->allModAt(i);
        if(candidate.value("fileName").toString() == arg_fileName)
        {
            mod = candidate;
            break;
        }
    }
    if(mod.isEmpty()) return;

    const QString latestVersionId = mod.value("latestVersionId").toString();
    if(latestVersionId.isEmpty())
    {
        emit errorOccurred(tr("No update available for %1").arg(mod.value("displayName").toString()));
        return;
    }

    if(mp_installer->modpackActive())
    {
        emit errorOccurred(tr("Wait for the modpack install to finish"));
        return;
    }

    //Installs the newer version and removes the old file once it lands
    ModResolveTask task;
    task.isProject = false;
    task.source = ModSource::normalized(mod.value("source").toString());
    task.id = latestVersionId;
    task.projectId = mod.value("projectId").toString();
    task.title = mod.value("displayName").toString();
    task.slug = mod.value("slug").toString();
    task.iconUrl = mod.value("iconUrl").toString();
    task.description = mod.value("description").toString();
    task.author = mod.value("author").toString();
    task.websiteUrl = mod.value("websiteUrl").toString();
    task.replaceFileName = mod.value("fileName").toString();

    mp_installer->enqueueUpdate(task);
}

void ModManager::resolveConflict(const QString& arg_keepFileName,
                                 const QStringList& arg_otherFileNames,
                                 const QString& arg_action)
{
    Q_UNUSED(arg_keepFileName)
    if(mf_serverBusy())
    {
        emit errorOccurred(tr("Stop the server before changing mods"));
        return;
    }

    const QString dir = mp_installedModel->contentDirPath();
    if(dir.isEmpty()) return;

    const QDir contentDir(dir);
    for(const QString& other : arg_otherFileNames)
    {
        if(arg_action == "delete")
        {
            if(QFile::remove(contentDir.absoluteFilePath(other)))
            {
                QString sidecarError;
                if(!ModSidecar::removeEntry(dir, ModSidecar::baseFileName(other), &sidecarError))
                    emit errorOccurred(sidecarError);
            }
            else emit errorOccurred(tr("Couldn't delete %1").arg(other));
        }
        else if(ModSidecar::baseFileName(other) == other
                && !QFile::rename(contentDir.absoluteFilePath(other),
                                  contentDir.absoluteFilePath(other + ModSidecar::DISABLED_SUFFIX)))
        {
            emit errorOccurred(tr("Couldn't disable %1").arg(other));
        }
    }

    mp_installedModel->refresh();
    emit modsChanged();
}

bool ModManager::mf_serverBusy() const
{
    if(mp_installer->modpackActive()) return true;
    if(!mp_server) return false;
    if(mp_server->modpackInstalling()) return true;

    switch(mp_server->status())
    {
        case Server::STARTING:
        case Server::RUNNING:
        case Server::STOPPING:
        case Server::GENERATING:
            return true;
        default:
            return false;
    }
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ModManager::server() const { return mp_server; }
ModBrowserModel* ModManager::browserModel() const { return mp_browserModel; }
InstalledModsModel* ModManager::installedModel() const { return mp_installedModel; }
bool ModManager::installActive() const { return mp_installer->active(); }
bool ModManager::modpackActive() const { return mp_installer->modpackActive(); }
int ModManager::installCompleted() const { return mp_installer->completed(); }
int ModManager::installTotal() const { return mp_installer->total(); }
QString ModManager::installCurrentName() const { return mp_installer->currentName(); }
bool ModManager::checkingUpdates() const { return mp_updateChecker->checking(); }

void ModManager::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;

    mp_installer->cancel();
    mp_updateChecker->cancel();
    mp_metadataEnricher->reset();

    mp_server = argp_server;
    mp_installer->setServer(argp_server);
    mp_browserModel->setServer(argp_server);
    mp_installedModel->setServer(argp_server);
    emit serverChanged();
}
