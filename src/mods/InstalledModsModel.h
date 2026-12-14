//---------------------------------------------------------------------------
// Filename: InstalledModsModel.h
// Author: Charles Bassani
// Description: Jars in a server's mods or plugins folder, enriched by the
//              Hopper sidecar metadata
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QList>
#include <QPointer>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class InstalledModsModel : public QAbstractListModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(Server* server READ server WRITE setServer NOTIFY serverChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY countChanged)
    Q_PROPERTY(int conflictCount READ conflictCount NOTIFY conflictsChanged)
    Q_PROPERTY(QString contentDirPath READ contentDirPath NOTIFY serverChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum Roles
    {
        FILE_NAME_ROLE = Qt::UserRole + 1,
        DISPLAY_NAME_ROLE,
        VERSION_ROLE,
        AUTHOR_ROLE,
        DESCRIPTION_ROLE,
        PROJECT_ID_ROLE,
        SLUG_ROLE,
        ICON_URL_ROLE,
        ENABLED_ROLE,
        FILE_PATH_ROLE,
        HAS_UPDATE_ROLE,
        LATEST_VERSION_ID_ROLE,
        LATEST_VERSION_NAME_ROLE,
        CONFLICT_ROLE,
        SOURCE_ROLE,
        WEBSITE_URL_ROLE
    };

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit InstalledModsModel(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void refresh();

    //Row of the filtered view
    Q_INVOKABLE QVariantMap modAt(int arg_row) const;

    //Row of the whole installed set, ignoring the search filter
    Q_INVOKABLE QVariantMap allModAt(int arg_row) const;
    Q_INVOKABLE bool isProjectInstalled(const QString& arg_projectId) const;

    //Groups of jars that collide (same project, or same derived name)
    Q_INVOKABLE QVariantList conflictGroups() const;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    int rowCount(const QModelIndex& arg_index = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;

    //Records the newest compatible version found by an update check
    void setUpdateInfo(const QString& arg_fileName,
                       const QString& arg_latestVersionId,
                       const QString& arg_latestVersionName,
                       bool arg_hasUpdate);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    Server* server() const;
    QString searchText() const;
    int count() const;
    int totalCount() const;
    int conflictCount() const;

    //Absolute mods or plugins folder, empty when the flavor has none
    QString contentDirPath() const;

    void setServer(Server* argp_server);
    void setSearchText(const QString& arg_text);

private:
    //-----------------------------------------------------------------------
    // Private Types
    //-----------------------------------------------------------------------
    struct ModRow
    {
        QString fileName;       //On disk, may end in .disabled
        QString baseFileName;   //.disabled stripped
        QString displayName;
        QString version;
        QString author;
        QString description;
        QString projectId;
        QString slug;
        QString iconUrl;
        QString source;         //"modrinth", "curseforge" or empty when unmatched
        QString websiteUrl;
        bool enabled = true;
        QString filePath;
        bool hasUpdate = false;
        QString latestVersionId;
        QString latestVersionName;
        QString conflictKey;
        bool conflict = false;
    };

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_applyFilter();
    void mf_recomputeConflicts();
    bool mf_matchesFilter(const ModRow& arg_row) const;
    int mf_indexOfFileInView(const QString& arg_fileName) const;
    QVariant mf_valueFor(const ModRow& arg_row, int arg_role) const;
    QVariantMap mf_mapFor(const ModRow& arg_row) const;
    static QString mf_normalizeName(const QString& arg_name);
    static void mf_deriveFromFileName(const QString& arg_base, QString* argp_name, QString* argp_version);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    QString m_searchText;
    QList<ModRow> m_allRows;   //Everything scanned from disk
    QList<ModRow> m_rows;      //Filtered view shown to QML
    int m_conflictCount = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverChanged();
    void searchTextChanged();
    void countChanged();
    void conflictsChanged();
    void refreshed();
};
