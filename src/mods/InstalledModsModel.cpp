//---------------------------------------------------------------------------
// Filename: InstalledModsModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "InstalledModsModel.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QHash>
#include <QJsonObject>
#include <QSet>

#include <utility>

#include "ModSidecar.h"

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
    QHash<QString, InstalledMod> previous;
    for(const InstalledMod& row : std::as_const(m_allRows)) previous.insert(row.fileName, row);

    m_allRows.clear();

    const QString dirPath = contentDirPath();
    if(!dirPath.isEmpty())
    {
        const QDir dir(dirPath);
        const QJsonObject sidecar = ModSidecar::read(dirPath);
        const QStringList entries = dir.entryList({"*.jar", QStringLiteral("*.jar") + ModSidecar::DISABLED_SUFFIX},
                                                  QDir::Files, QDir::Name);

        for(const QString& fileName : entries)
        {
            InstalledMod row = InstalledMod::fromFile(dir, fileName, sidecar);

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
    return m_rows.at(arg_row).toMap();
}

QVariantMap InstalledModsModel::allModAt(int arg_row) const
{
    if(arg_row < 0 || arg_row >= m_allRows.size()) return {};
    return m_allRows.at(arg_row).toMap();
}

bool InstalledModsModel::isProjectInstalled(const QString& arg_projectId) const
{
    if(arg_projectId.isEmpty()) return false;

    for(const InstalledMod& row : m_allRows)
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
    for(const InstalledMod& row : m_allRows)
    {
        if(!buckets.contains(row.conflictKey)) order.append(row.conflictKey);
        buckets[row.conflictKey].append(row.toMap());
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
    for(InstalledMod& row : m_allRows)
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
        InstalledMod& row = m_rows[viewRow];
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
GameInstance* InstalledModsModel::instance() const { return mp_instance; }
QString InstalledModsModel::searchText() const { return m_searchText; }
int InstalledModsModel::count() const { return m_rows.size(); }
int InstalledModsModel::totalCount() const { return m_allRows.size(); }
int InstalledModsModel::conflictCount() const { return m_conflictCount; }

QString InstalledModsModel::contentDirPath() const
{
    if(!mp_instance) return {};

    const QString dirName = mp_instance->flavorInfo().contentDirName();
    if(dirName.isEmpty()) return {};

    return mp_instance->dir().absoluteFilePath(dirName);
}

void InstalledModsModel::setInstance(GameInstance* argp_instance)
{
    if(argp_instance == mp_instance) return;

    if(mp_instance) mp_instance->disconnect(this);
    mp_instance = argp_instance;

    if(mp_instance)
    {
        QObject::connect(mp_instance, &GameInstance::flavorInfoChanged, this, &InstalledModsModel::refresh);
        QObject::connect(mp_instance, &GameInstance::dirChanged, this, &InstalledModsModel::refresh);
    }

    emit instanceChanged();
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
    QList<InstalledMod> nextRows;
    for(const InstalledMod& row : std::as_const(m_allRows))
    {
        if(mf_matchesFilter(row)) nextRows.append(row);
    }

    QSet<QString> nextFileNames;
    for(const InstalledMod& row : std::as_const(nextRows)) nextFileNames.insert(row.fileName);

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
    for(InstalledMod& row : m_allRows)
    {
        row.conflictKey = !row.projectId.isEmpty() ? ("p:" + row.projectId)
                                                   : ("n:" + row.normalizedName());
        counts[row.conflictKey] += 1;
    }

    QSet<QString> conflictedKeys;
    for(auto it = counts.constBegin(); it != counts.constEnd(); ++it)
    {
        if(it.value() > 1) conflictedKeys.insert(it.key());
    }

    for(InstalledMod& row : m_allRows) row.conflict = conflictedKeys.contains(row.conflictKey);

    m_conflictCount = conflictedKeys.size();
    emit conflictsChanged();
}

bool InstalledModsModel::mf_matchesFilter(const InstalledMod& arg_row) const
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

QVariant InstalledModsModel::mf_valueFor(const InstalledMod& arg_row, int arg_role) const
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
