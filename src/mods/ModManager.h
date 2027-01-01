//---------------------------------------------------------------------------
// Filename: ModManager.h
// Author: Charles Bassani
// Description: What the mods tab can do to one server's mods or plugins
//              folder; installs, update checks and metadata lookups run in
//              their own classes
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVariantList>

#include "InstalledModsModel.h"
#include "ModBrowserModel.h"
#include "../server/Server.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class ModInstaller;
class ModMetadataEnricher;
class ModUpdateChecker;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(Server* server READ server WRITE setServer NOTIFY serverChanged)
    Q_PROPERTY(ModBrowserModel* browserModel READ browserModel CONSTANT)
    Q_PROPERTY(InstalledModsModel* installedModel READ installedModel CONSTANT)
    Q_PROPERTY(bool installActive READ installActive NOTIFY installStateChanged)
    Q_PROPERTY(bool modpackActive READ modpackActive NOTIFY installStateChanged)
    Q_PROPERTY(int installCompleted READ installCompleted NOTIFY installStateChanged)
    Q_PROPERTY(int installTotal READ installTotal NOTIFY installStateChanged)
    Q_PROPERTY(QString installCurrentName READ installCurrentName NOTIFY installStateChanged)
    Q_PROPERTY(bool checkingUpdates READ checkingUpdates NOTIFY checkingUpdatesChanged)

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    //Installs the newest compatible version plus its required dependencies;
    //an empty source means Modrinth
    Q_INVOKABLE void installProject(const QString& arg_projectId,
                                    const QString& arg_title,
                                    const QString& arg_slug,
                                    const QString& arg_iconUrl,
                                    const QString& arg_description,
                                    const QString& arg_author,
                                    const QString& arg_source = QString(),
                                    const QString& arg_websiteUrl = QString());

    //Downloads the newest compatible pack version and installs its files
    //and overrides into this server; refused while the server runs
    Q_INVOKABLE void installModpack(const QString& arg_projectId,
                                    const QString& arg_title,
                                    const QString& arg_source);

    Q_INVOKABLE void setModEnabled(const QString& arg_fileName, bool arg_enabled);
    Q_INVOKABLE void deleteMod(const QString& arg_fileName);
    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void updateMod(const QString& arg_fileName);

    //Keeps one file and applies "disable" or "delete" to the others
    Q_INVOKABLE void resolveConflict(const QString& arg_keepFileName,
                                     const QStringList& arg_otherFileNames,
                                     const QString& arg_action);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    Server* server() const;
    ModBrowserModel* browserModel() const;
    InstalledModsModel* installedModel() const;
    bool installActive() const;
    bool modpackActive() const;
    int installCompleted() const;
    int installTotal() const;
    QString installCurrentName() const;
    bool checkingUpdates() const;

    void setServer(Server* argp_server);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    bool mf_serverBusy() const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    ModBrowserModel* mp_browserModel = nullptr;
    InstalledModsModel* mp_installedModel = nullptr;
    ModInstaller* mp_installer = nullptr;
    ModUpdateChecker* mp_updateChecker = nullptr;
    ModMetadataEnricher* mp_metadataEnricher = nullptr;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverChanged();
    void installStateChanged();
    void installFinished();
    void checkingUpdatesChanged();
    void modsChanged();
    void errorOccurred(const QString& arg_message);
    void projectInstallFailed(const QString& arg_projectId);

    //arg_blockedFiles: [{ name, url }] to download by hand from CurseForge
    void modpackInstalled(const QString& arg_title, const QVariantList& arg_blockedFiles);
};
