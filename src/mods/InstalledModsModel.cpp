//---------------------------------------------------------------------------
// Filename: InstalledModsModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "InstalledModsModel.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

#include <utility>

#include "ModrinthApi.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
InstalledModsModel::InstalledModsModel(QObject* argp_parent)
    : QAbstractListModel(argp_parent) {}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void InstalledModsModel::refresh()
{
    //Update results are only known for the files they were checked against
    QHash<QString, ModRow> previous;
    for(const ModRow& row : std::as_const(m_allRows)) previous.insert(row.fileName, row);

    m_allRows.clear();

    const QString dirPath = contentDirPath();
    if(!dirPath.isEmpty())
    {
        const QDir dir(dirPath);
        const QJsonObject sidecar = ModrinthApi::readSidecar(dirPath);
        const QStringList entries = dir.entryList({"*.jar", QStringLiteral("*.jar") + ModrinthApi::DISABLED_SUFFIX},
                                                  QDir::Files, QDir::Name);

        for(const QString& fileName : entries)
        {
            ModRow row;
            row.fileName = fileName;
            row.baseFileName = ModrinthApi::baseFileName(fileName);
            row.enabled = row.baseFileName == fileName;
            row.filePath = dir.absoluteFilePath(fileName);

            const QJsonObject meta = sidecar.value(row.baseFileName).toObject();
            if(!meta.isEmpty())
            {
                row.projectId = meta.value("projectId").toString();
                row.slug = meta.value("slug").toString();
                row.displayName = meta.value("name").toString();
                row.version = meta.value("version").toString();
                row.author = meta.value("author").toString();
                row.description = meta.value("description").toString();
                row.iconUrl = meta.value("iconUrl").toString();
                row.websiteUrl = meta.value("websiteUrl").toString();

                //Entries written before CurseForge support are Modrinth's
                row.source = meta.value("source").toString();
                if(row.source.isEmpty() && !row.projectId.isEmpty())
                    row.source = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
            }

            if(row.displayName.isEmpty() || row.version.isEmpty())
            {
                QString derivedName;
                QString derivedVersion;
                mf_deriveFromFileName(row.baseFileName, &derivedName, &derivedVersion);
                if(row.displayName.isEmpty()) row.displayName = derivedName;
                if(row.version.isEmpty()) row.version = derivedVersion;
            }

            const auto it = previous.constFind(fileName);
            if(it != previous.constEnd() && it->projectId == row.projectId)
            {
                row.hasUpdate = it->hasUpdate;
                row.latestVersionId = it->latestVersionId;
                row.latestVersionName = it->latestVersionName;
            }

            m_allRows.append(row);
        }
    }

    mf_recomputeConflicts();
    mf_applyFilter();
    emit refreshed();
}

QVariantMap InstalledModsModel::modAt(int arg_row) const
{
    if(arg_row < 0 || arg_row >= m_rows.size()) return {};
    return mf_mapFor(m_rows.at(arg_row));
}

QVariantMap InstalledModsModel::allModAt(int arg_row) const
{
    if(arg_row < 0 || arg_row >= m_allRows.size()) return {};
    return mf_mapFor(m_allRows.at(arg_row));
}

bool InstalledModsModel::isProjectInstalled(const QString& arg_projectId) const
{
    if(arg_projectId.isEmpty()) return false;

    for(const ModRow& row : m_allRows)
    {
        if(row.projectId == arg_projectId) return true;
    }
    return false;
}

QVariantList InstalledModsModel::conflictGroups() const
{
    //Bucket every row, not just the filtered view, then keep shared buckets
    QHash<QString, QVariantList> buckets;
    QStringList order;
    for(const ModRow& row : m_allRows)
    {
        if(!buckets.contains(row.conflictKey)) order.append(row.conflictKey);
        buckets[row.conflictKey].append(mf_mapFor(row));
    }

    QVariantList groups;
    for(const QString& key : std::as_const(order))
    {
        const QVariantList members = buckets.value(key);
        if(members.size() > 1) groups.append(QVariant(members));
    }
    return groups;
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int InstalledModsModel::rowCount(const QModelIndex& arg_index) const
{
    return arg_index.isValid() ? 0 : m_rows.size();
}

QVariant InstalledModsModel::data(const QModelIndex& arg_index, int arg_role) const
{
    if(!arg_index.isValid() || arg_index.row() >= m_rows.size()) return {};
    return mf_valueFor(m_rows.at(arg_index.row()), arg_role);
}

QHash<int, QByteArray> InstalledModsModel::roleNames() const
{
    //"enabled" would shadow Item.enabled in delegates
    return {{FILE_NAME_ROLE, "fileName"},
            {DISPLAY_NAME_ROLE, "displayName"},
            {VERSION_ROLE, "version"},
            {AUTHOR_ROLE, "author"},
            {DESCRIPTION_ROLE, "description"},
            {PROJECT_ID_ROLE, "projectId"},
            {SLUG_ROLE, "slug"},
            {ICON_URL_ROLE, "iconUrl"},
            {ENABLED_ROLE, "modEnabled"},
            {FILE_PATH_ROLE, "filePath"},
            {HAS_UPDATE_ROLE, "hasUpdate"},
            {LATEST_VERSION_ID_ROLE, "latestVersionId"},
            {LATEST_VERSION_NAME_ROLE, "latestVersionName"},
            {CONFLICT_ROLE, "conflict"},
            {SOURCE_ROLE, "source"},
            {WEBSITE_URL_ROLE, "websiteUrl"}};
}

void InstalledModsModel::setUpdateInfo(const QString& arg_fileName,
                                       const QString& arg_latestVersionId,
                                       const QString& arg_latestVersionName,
                                       bool arg_hasUpdate)
{
    for(ModRow& row : m_allRows)
    {
        if(row.fileName == arg_fileName)
        {
            row.latestVersionId = arg_latestVersionId;
            row.latestVersionName = arg_latestVersionName;
            row.hasUpdate = arg_hasUpdate;
            break;
        }
    }

    const int viewRow = mf_indexOfFileInView(arg_fileName);
    if(viewRow >= 0)
    {
        ModRow& row = m_rows[viewRow];
        row.latestVersionId = arg_latestVersionId;
        row.latestVersionName = arg_latestVersionName;
        row.hasUpdate = arg_hasUpdate;

        const QModelIndex changed = index(viewRow);
        emit dataChanged(changed, changed, {HAS_UPDATE_ROLE, LATEST_VERSION_ID_ROLE, LATEST_VERSION_NAME_ROLE});
    }
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* InstalledModsModel::server() const { return mp_server; }
QString InstalledModsModel::searchText() const { return m_searchText; }
int InstalledModsModel::count() const { return m_rows.size(); }
int InstalledModsModel::totalCount() const { return m_allRows.size(); }
int InstalledModsModel::conflictCount() const { return m_conflictCount; }

QString InstalledModsModel::contentDirPath() const
{
    if(!mp_server) return {};

    const QString dirName = mp_server->flavorInfo().contentDirName();
    if(dirName.isEmpty()) return {};

    return mp_server->serverDir().absoluteFilePath(dirName);
}

void InstalledModsModel::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;

    if(mp_server) mp_server->disconnect(this);
    mp_server = argp_server;

    if(mp_server)
    {
        QObject::connect(mp_server, &Server::flavorInfoChanged, this, &InstalledModsModel::refresh);
        QObject::connect(mp_server, &Server::serverDirChanged, this, &InstalledModsModel::refresh);
    }

    emit serverChanged();
    refresh();
}

void InstalledModsModel::setSearchText(const QString& arg_text)
{
    if(arg_text == m_searchText) return;

    m_searchText = arg_text;
    mf_applyFilter();
    emit searchTextChanged();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void InstalledModsModel::mf_applyFilter()
{
    QList<ModRow> nextRows;
    for(const ModRow& row : std::as_const(m_allRows))
    {
        if(mf_matchesFilter(row)) nextRows.append(row);
    }

    QSet<QString> nextFileNames;
    for(const ModRow& row : std::as_const(nextRows)) nextFileNames.insert(row.fileName);

    //Remove rows that left the view, then insert or update in order so
    //delegates animate instead of the whole list resetting
    for(int i = m_rows.size() - 1; i >= 0; --i)
    {
        if(nextFileNames.contains(m_rows.at(i).fileName)) continue;

        beginRemoveRows(QModelIndex(), i, i);
        m_rows.removeAt(i);
        endRemoveRows();
    }

    for(int i = 0; i < nextRows.size(); ++i)
    {
        const bool existing = i < m_rows.size() && m_rows.at(i).fileName == nextRows.at(i).fileName;
        if(existing)
        {
            m_rows[i] = nextRows.at(i);
            const QModelIndex changed = index(i);
            emit dataChanged(changed, changed);
            continue;
        }

        beginInsertRows(QModelIndex(), i, i);
        m_rows.insert(i, nextRows.at(i));
        endInsertRows();
    }

    //Rows left over when an existing name moved further down
    if(m_rows.size() > nextRows.size())
    {
        beginRemoveRows(QModelIndex(), nextRows.size(), m_rows.size() - 1);
        m_rows.resize(nextRows.size());
        endRemoveRows();
    }

    emit countChanged();
}

void InstalledModsModel::mf_recomputeConflicts()
{
    //Prefer the Modrinth project id; otherwise a normalized display name so
    //two copies of the same jar with different file names still collide
    QHash<QString, int> counts;
    for(ModRow& row : m_allRows)
    {
        row.conflictKey = !row.projectId.isEmpty() ? ("p:" + row.projectId)
                                                   : ("n:" + mf_normalizeName(row.displayName));
        counts[row.conflictKey] += 1;
    }

    QSet<QString> conflictedKeys;
    for(auto it = counts.constBegin(); it != counts.constEnd(); ++it)
    {
        if(it.value() > 1) conflictedKeys.insert(it.key());
    }

    for(ModRow& row : m_allRows) row.conflict = conflictedKeys.contains(row.conflictKey);

    m_conflictCount = conflictedKeys.size();
    emit conflictsChanged();
}

bool InstalledModsModel::mf_matchesFilter(const ModRow& arg_row) const
{
    const QString needle = m_searchText.trimmed();
    if(needle.isEmpty()) return true;

    return arg_row.displayName.contains(needle, Qt::CaseInsensitive)
           || arg_row.baseFileName.contains(needle, Qt::CaseInsensitive)
           || arg_row.author.contains(needle, Qt::CaseInsensitive)
           || arg_row.description.contains(needle, Qt::CaseInsensitive);
}

int InstalledModsModel::mf_indexOfFileInView(const QString& arg_fileName) const
{
    for(int i = 0; i < m_rows.size(); ++i)
    {
        if(m_rows[i].fileName == arg_fileName || m_rows[i].baseFileName == arg_fileName) return i;
    }
    return -1;
}

QVariant InstalledModsModel::mf_valueFor(const ModRow& arg_row, int arg_role) const
{
    switch(arg_role)
    {
        case FILE_NAME_ROLE: return arg_row.fileName;
        case DISPLAY_NAME_ROLE: return arg_row.displayName;
        case VERSION_ROLE: return arg_row.version;
        case AUTHOR_ROLE: return arg_row.author;
        case DESCRIPTION_ROLE: return arg_row.description;
        case PROJECT_ID_ROLE: return arg_row.projectId;
        case SLUG_ROLE: return arg_row.slug;
        case ICON_URL_ROLE: return arg_row.iconUrl;
        case ENABLED_ROLE: return arg_row.enabled;
        case FILE_PATH_ROLE: return arg_row.filePath;
        case HAS_UPDATE_ROLE: return arg_row.hasUpdate;
        case LATEST_VERSION_ID_ROLE: return arg_row.latestVersionId;
        case LATEST_VERSION_NAME_ROLE: return arg_row.latestVersionName;
        case CONFLICT_ROLE: return arg_row.conflict;
        case SOURCE_ROLE: return arg_row.source;
        case WEBSITE_URL_ROLE: return arg_row.websiteUrl;
        default: return {};
    }
}

QVariantMap InstalledModsModel::mf_mapFor(const ModRow& arg_row) const
{
    QVariantMap map;
    map["fileName"] = arg_row.fileName;
    map["baseFileName"] = arg_row.baseFileName;
    map["displayName"] = arg_row.displayName;
    map["version"] = arg_row.version;
    map["author"] = arg_row.author;
    map["description"] = arg_row.description;
    map["projectId"] = arg_row.projectId;
    map["slug"] = arg_row.slug;
    map["iconUrl"] = arg_row.iconUrl;
    map["enabled"] = arg_row.enabled;
    map["filePath"] = arg_row.filePath;
    map["hasUpdate"] = arg_row.hasUpdate;
    map["latestVersionId"] = arg_row.latestVersionId;
    map["latestVersionName"] = arg_row.latestVersionName;
    map["conflict"] = arg_row.conflict;
    map["source"] = arg_row.source;
    map["websiteUrl"] = arg_row.websiteUrl;
    return map;
}

QString InstalledModsModel::mf_normalizeName(const QString& arg_name)
{
    static const QRegularExpression nonAlphaNumeric("[^a-z0-9]");
    QString normalized = arg_name.toLower();
    normalized.remove(nonAlphaNumeric);
    return normalized;
}

void InstalledModsModel::mf_deriveFromFileName(const QString& arg_base, QString* argp_name, QString* argp_version)
{
    //"sodium-fabric-0.5.3+mc1.20.1.jar" becomes "Sodium fabric", "0.5.3+mc1.20.1"
    QString stem = arg_base;
    if(stem.endsWith(".jar", Qt::CaseInsensitive)) stem.chop(4);

    QString name = stem;
    QString version;

    //The first separator followed by a digit marks the version boundary
    static const QRegularExpression versionBoundary("[-_ +](?=\\d)");
    const QRegularExpressionMatch match = versionBoundary.match(stem);
    if(match.hasMatch())
    {
        name = stem.left(match.capturedStart());
        version = stem.mid(match.capturedEnd());
    }

    name.replace('_', ' ');
    name.replace('-', ' ');
    name = name.trimmed();
    if(!name.isEmpty()) name[0] = name[0].toUpper();

    if(argp_name) *argp_name = name.isEmpty() ? stem : name;
    if(argp_version) *argp_version = version;
}
