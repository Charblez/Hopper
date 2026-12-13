//---------------------------------------------------------------------------
// Filename: DatabaseManager.h
// Author: Charles Bassani
// Description: Handles Database transactions
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QSqlDatabase>

#include "../flavor/FlavorInfo.h"
#include "../version/VersionInfo.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class DatabaseManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager(DatabaseManager&&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;
    DatabaseManager& operator=(DatabaseManager&&) = delete;
    static DatabaseManager& instance();

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    bool init();
    bool moveConnectionToThread(QThread* argp_thread);
    bool insertVersionList(FlavorInfo::eFlavors arg_flavor, const QList<VersionInfo>& arg_versions);
    bool replaceVersionList(FlavorInfo::eFlavors arg_flavor, const QList<VersionInfo>& arg_versions);
    bool insertVersion(FlavorInfo::eFlavors arg_flavor, VersionInfo arg_version);
    bool getVersionList(QList<VersionInfo>& arg_list, FlavorInfo::eFlavors arg_flavor);

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit DatabaseManager(QObject* argp_parent = nullptr);
    ~DatabaseManager();

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_ensureDatabaseDir();
    QString databaseFilePath();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QSqlDatabase m_db;
};
