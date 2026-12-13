//---------------------------------------------------------------------------
// Filename: DatabaseManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "DatabaseManager.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QStandardPaths>
#include <QSqlQuery>
#include <QSqlError>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool DatabaseManager::init()
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(databaseFilePath());
    mf_ensureDatabaseDir();

    if(!m_db.open())
    {
        qCCritical(DB) << "Error: Connection with database failed:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery schemaQuery;
    if(!schemaQuery.exec(R"(CREATE TABLE IF NOT EXISTS versions (
                                version_id INTEGER PRIMARY KEY AUTOINCREMENT,
                                version TEXT NOT NULL,
                                flavor INT NOT NULL,
                                release_type INT NOT NULL,
                                release_time TEXT,
                                UNIQUE(version, flavor)
                            );)"))
    {
        qCCritical(DB) << "Couldn't create versions table in database: " << schemaQuery.lastError().text();
        m_db.close();
        return false;
    }

    qCDebug(DB) << "Connection to database established";
    m_db.close();
    return true;
}

bool DatabaseManager::moveConnectionToThread(QThread* argp_thread)
{
    if(!m_db.isValid()) return true;
    m_db.close();
    if(m_db.moveToThread(argp_thread)) return true;

    // Dispose of a failed connection on its owning thread.
    const QString connectionName = m_db.connectionName();
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(connectionName);
    return false;
}

bool DatabaseManager::insertVersionList(FlavorInfo::eFlavors arg_flavor, const QList<VersionInfo> &arg_versions)
{
    if(!m_db.isOpen() && !m_db.open())
    {
        qCCritical(DB) << "Error: Connection with database failed:" << m_db.lastError().text();
        return false;
    }

    if(!m_db.transaction())
    {
        qCCritical(DB) << "Error: Couldn't start database transaction:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery versionQuery;
    versionQuery.prepare(R"(
        INSERT OR IGNORE INTO versions (version, flavor, release_type, release_time)
        VALUES (:version, :flavor, :release_type, :release_time)
    )");

    for(const VersionInfo& info : arg_versions)
    {
        versionQuery.bindValue(":version", info.version);
        versionQuery.bindValue(":flavor", arg_flavor);
        versionQuery.bindValue(":release_type", info.releaseType);
        versionQuery.bindValue(":release_time", info.releaseTime.toString(Qt::ISODate));

        if(!versionQuery.exec())
        {
            qCCritical(DB) << "Insert failed, rolling back transaction:" << versionQuery.lastError().text();
            m_db.rollback();
            m_db.close();
            return false;
        }
    }

    if(!m_db.commit())
    {
        qCCritical(DB) << "Transaction commit failed:" << m_db.lastError().text();
        m_db.rollback();
        m_db.close();
        return false;
    }

    m_db.close();
    qCDebug(DB) << "Version list transaction committed";
    return true;
}

bool DatabaseManager::replaceVersionList(FlavorInfo::eFlavors arg_flavor, const QList<VersionInfo> &arg_versions)
{
    if(!m_db.isOpen() && !m_db.open())
    {
        qCCritical(DB) << "Error: Connection with database failed:" << m_db.lastError().text();
        return false;
    }

    if(!m_db.transaction())
    {
        qCCritical(DB) << "Error: Couldn't start database transaction:" << m_db.lastError().text();
        m_db.close();
        return false;
    }

    //Drop versions the flavor no longer lists
    QSqlQuery deleteQuery;
    deleteQuery.prepare("DELETE FROM versions WHERE flavor = :flavor");
    deleteQuery.bindValue(":flavor", arg_flavor);
    if(!deleteQuery.exec())
    {
        qCCritical(DB) << "Clearing versions failed, rolling back transaction:" << deleteQuery.lastError().text();
        m_db.rollback();
        m_db.close();
        return false;
    }

    QSqlQuery versionQuery;
    versionQuery.prepare(R"(
        INSERT OR IGNORE INTO versions (version, flavor, release_type, release_time)
        VALUES (:version, :flavor, :release_type, :release_time)
    )");

    for(const VersionInfo& info : arg_versions)
    {
        versionQuery.bindValue(":version", info.version);
        versionQuery.bindValue(":flavor", arg_flavor);
        versionQuery.bindValue(":release_type", info.releaseType);
        versionQuery.bindValue(":release_time", info.releaseTime.toString(Qt::ISODate));

        if(!versionQuery.exec())
        {
            qCCritical(DB) << "Insert failed, rolling back transaction:" << versionQuery.lastError().text();
            m_db.rollback();
            m_db.close();
            return false;
        }
    }

    if(!m_db.commit())
    {
        qCCritical(DB) << "Transaction commit failed:" << m_db.lastError().text();
        m_db.rollback();
        m_db.close();
        return false;
    }

    m_db.close();
    qCDebug(DB) << "Version list replaced for flavor" << arg_flavor;
    return true;
}

bool DatabaseManager::insertVersion(FlavorInfo::eFlavors arg_flavor, VersionInfo arg_version)
{
    if(!m_db.open())
    {
        qCCritical(DB) << "Error: Connection failed:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery versionQuery;
    versionQuery.prepare(R"(
        INSERT OR IGNORE INTO versions (version, flavor, release_type, release_time)
        VALUES (:version, :flavor, :release_type, :release_time)
    )");

    versionQuery.bindValue(":version", arg_version.version);
    versionQuery.bindValue(":flavor", arg_flavor);
    versionQuery.bindValue(":release_type", arg_version.releaseType);
    versionQuery.bindValue(":release_time", arg_version.releaseTime.toString(Qt::ISODate));

    if(!versionQuery.exec())
    {
        qCCritical(DB) << "Insert failed:" << versionQuery.lastError().text();
        m_db.close();
        return false;
    }

    m_db.close();
    qCDebug(DB) << "Version inserted";
    return true;
}

bool DatabaseManager::getVersionList(QList<VersionInfo> &arg_list, FlavorInfo::eFlavors arg_flavor)
{
    if(!m_db.open())
    {
        qCCritical(DB) << "Error: Connection failed:" << m_db.lastError().text();
        return false;
    }

    QSqlQuery versionQuery;
    //Vanilla is authoritative for release type and time; versions it
    //doesn't know keep the flavor's own guess and sort by version
    versionQuery.prepare(R"(
        SELECT target.version AS version,
               COALESCE(vanilla.release_type, target.release_type) AS release_type,
               COALESCE(NULLIF(vanilla.release_time, ''), target.release_time) AS release_time
        FROM versions target
        LEFT JOIN versions vanilla
            ON target.version = vanilla.version
            AND vanilla.flavor = 0
        WHERE target.flavor = :flavor
        ORDER BY release_time DESC, target.version_id ASC;
    )");

    versionQuery.bindValue(":flavor", arg_flavor);

    if(!versionQuery.exec())
    {
        qCCritical(DB) << "Version list fetch failed:" << versionQuery.lastError().text();
        m_db.close();
        return false;
    }

    arg_list.clear();
    VersionInfo info;
    while(versionQuery.next())
    {
        info.version = versionQuery.value("version").toString();
        info.releaseType = static_cast<VersionInfo::eReleaseTypes>(versionQuery.value("release_type").toInt());
        info.releaseTime = QDateTime::fromString(versionQuery.value("release_time").toString(), Qt::ISODate);
        arg_list.append(info);
    }

    m_db.close();
    qCDebug(DB) << "Version list fetched";
    return true;
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
DatabaseManager::DatabaseManager(QObject *argp_parent)
    : QObject(argp_parent) {}

DatabaseManager::~DatabaseManager()
{
    if(m_db.isOpen()) m_db.close();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void DatabaseManager::mf_ensureDatabaseDir()
{
    QDir baseDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    QDir configDir(baseDir.filePath("database"));

    if(!configDir.exists())
    {
        configDir.mkpath(".");
        qCWarning(CORE) << "Database dir missing. Recreated";
    }
}

QString DatabaseManager::databaseFilePath()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    return QDir::cleanPath(base + "/database/hopper.db");
}
