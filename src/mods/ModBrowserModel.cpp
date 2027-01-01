//---------------------------------------------------------------------------
// Filename: ModBrowserModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModBrowserModel.h"
//---------------------------------------------------------------------------

#include "CurseForgeApi.h"
#include "ModCategoryLoader.h"
#include "ModDetailsLoader.h"
#include "ModrinthApi.h"
#include "ModSearchLoader.h"
#include "ModSearchQuery.h"
#include "ModSource.h"
#include "../core/SettingsManager.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModBrowserModel::ModBrowserModel(QObject* argp_parent)
    : QAbstractListModel(argp_parent)
{
    mp_categories = new ModCategoryLoader(this);
    mp_details = new ModDetailsLoader(this);
    mp_search = new ModSearchLoader(this);
    QObject::connect(mp_categories, &ModCategoryLoader::changed, this, &ModBrowserModel::categoriesChanged);
    QObject::connect(mp_categories, &ModCategoryLoader::errorOccurred, this, &ModBrowserModel::errorOccurred);
    QObject::connect(mp_details, &ModDetailsLoader::ready, this, &ModBrowserModel::projectDetailsReady);
    QObject::connect(mp_details, &ModDetailsLoader::errorOccurred, this, &ModBrowserModel::errorOccurred);
    QObject::connect(mp_search, &ModSearchLoader::loadingChanged, this, &ModBrowserModel::loadingChanged);
    QObject::connect(mp_search, &ModSearchLoader::errorOccurred, this, &ModBrowserModel::errorOccurred);
    QObject::connect(mp_search, &ModSearchLoader::pageReady, this, [this](const ModSearchPage& arg_page, int arg_offset)
    {
        m_totalHits = arg_page.totalHits;
        mf_applyHits(arg_page.hits, arg_offset);
    });

    //Removing the key falls back to Modrinth
    AppSettings* p_settings = SettingsManager::instance().appSettings();
    QObject::connect(p_settings, &AppSettings::curseForgeApiKeyChanged, this, [this]()
    {
        if(ModSource::isCurseForge(m_source) && !CurseForgeApi::hasApiKey())
            setSource(QString::fromLatin1(ModrinthApi::SOURCE_NAME));
    });
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ModBrowserModel::search()
{
    mp_search->fetch(mf_query(0), m_source);
}

void ModBrowserModel::loadMore()
{
    if(mp_search->loading() || !hasMore()) return;

    mp_search->fetch(mf_query(m_hits.size()), m_source);
}

void ModBrowserModel::clear()
{
    m_totalHits = 0;

    mp_details->cancel();
    mp_search->cancel();

    if(!m_hits.isEmpty())
    {
        beginResetModel();
        m_hits.clear();
        endResetModel();
    }

    emit statsChanged();
}

QVariantMap ModBrowserModel::projectAt(int arg_row) const
{
    if(arg_row < 0 || arg_row >= m_hits.size()) return {};
    return m_hits.at(arg_row).toMap();
}

QString ModBrowserModel::projectIdAt(int arg_row) const
{
    if(arg_row < 0 || arg_row >= m_hits.size()) return {};
    return m_hits.at(arg_row).projectId;
}

void ModBrowserModel::fetchProjectDetails(const QString& arg_projectIdOrSlug, const QString& arg_source)
{
    const QString key = arg_projectIdOrSlug.trimmed();
    if(key.isEmpty()) return;

    mp_details->fetch(key, arg_source.isEmpty() ? m_source : arg_source);
}

void ModBrowserModel::fetchCategories()
{
    const ModSearchQuery query = mf_query(0);
    mp_categories->fetch(m_source, query.projectType(), CurseForgeApi::classId(query.flavorInfo, m_modpacks));
}

void ModBrowserModel::toggleCategory(const QString& arg_name)
{
    if(arg_name.isEmpty()) return;

    QStringList names = m_selectedCategories;
    if(names.contains(arg_name)) names.removeAll(arg_name);
    else names.append(arg_name);
    setSelectedCategories(names);
}

void ModBrowserModel::clearCategories()
{
    setSelectedCategories({});
}

QString ModBrowserModel::categoryDisplayName(const QString& arg_name) const
{
    return mp_categories->displayName(arg_name);
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int ModBrowserModel::rowCount(const QModelIndex& arg_index) const
{
    return arg_index.isValid() ? 0 : m_hits.size();
}

QVariant ModBrowserModel::data(const QModelIndex& arg_index, int arg_role) const
{
    if(!arg_index.isValid() || arg_index.row() >= m_hits.size()) return {};
    return mf_valueFor(m_hits.at(arg_index.row()), arg_role);
}

QHash<int, QByteArray> ModBrowserModel::roleNames() const
{
    return {{PROJECT_ID_ROLE, "projectId"},
            {SLUG_ROLE, "slug"},
            {TITLE_ROLE, "title"},
            {DESCRIPTION_ROLE, "description"},
            {AUTHOR_ROLE, "author"},
            {ICON_URL_ROLE, "iconUrl"},
            {DOWNLOADS_ROLE, "downloads"},
            {CATEGORIES_ROLE, "categories"},
            {SOURCE_ROLE, "source"},
            {WEBSITE_URL_ROLE, "websiteUrl"},
            {DOWNLOADABLE_ROLE, "downloadable"}};
}

QString ModBrowserModel::modrinthSearchUrl(int arg_offset) const
{
    return mf_query(arg_offset).modrinthUrl();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ModBrowserModel::server() const { return mp_server; }
QString ModBrowserModel::searchText() const { return m_searchText; }
bool ModBrowserModel::loading() const { return mp_search->loading(); }
bool ModBrowserModel::hasMore() const { return m_hits.size() < m_totalHits && m_hits.size() < MAX_HITS; }
int ModBrowserModel::totalHits() const { return m_totalHits; }
QVariantList ModBrowserModel::categories() const { return mp_categories->categories(); }
bool ModBrowserModel::categoriesLoading() const { return mp_categories->loading(); }
QStringList ModBrowserModel::selectedCategories() const { return m_selectedCategories; }
QString ModBrowserModel::source() const { return m_source; }
bool ModBrowserModel::modpacks() const { return m_modpacks; }
bool ModBrowserModel::serverSideOnly() const { return m_serverSideOnly; }

void ModBrowserModel::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;

    clear();
    mf_resetCategories();
    if(!m_serverSideOnly)
    {
        m_serverSideOnly = true;
        emit serverSideOnlyChanged();
    }
    mp_server = argp_server;
    emit serverChanged();
}

void ModBrowserModel::setSearchText(const QString& arg_text)
{
    if(arg_text == m_searchText) return;

    m_searchText = arg_text;
    emit searchTextChanged();
}

void ModBrowserModel::setSelectedCategories(const QStringList& arg_names)
{
    QStringList names;
    for(const QString& name : arg_names)
    {
        const QString trimmed = name.trimmed();
        if(!trimmed.isEmpty() && !names.contains(trimmed)) names.append(trimmed);
    }

    if(names == m_selectedCategories) return;

    m_selectedCategories = names;
    emit selectedCategoriesChanged();

    //Filters apply right away, starting again from the first page
    if(mp_server) search();
}

void ModBrowserModel::setSource(const QString& arg_source)
{
    const QString source = ModSource::normalized(arg_source);
    if(source == m_source) return;

    clear();
    mf_resetCategories();
    m_source = source;
    emit sourceChanged();
}

void ModBrowserModel::setModpacks(bool arg_modpacks)
{
    if(arg_modpacks == m_modpacks) return;

    clear();
    mf_resetCategories();
    m_modpacks = arg_modpacks;
    emit modpacksChanged();
}

void ModBrowserModel::setServerSideOnly(bool arg_serverSideOnly)
{
    if(arg_serverSideOnly == m_serverSideOnly) return;

    m_serverSideOnly = arg_serverSideOnly;
    emit serverSideOnlyChanged();

    //Filter applies right away, starting again from the first page
    if(mp_server) search();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
ModSearchQuery ModBrowserModel::mf_query(int arg_offset) const
{
    ModSearchQuery query;
    query.searchText = m_searchText;
    query.flavorInfo = mp_server ? mp_server->flavorInfo() : FlavorInfo();
    query.gameVersion = mp_server ? mp_server->versionInfo().version : QString();
    query.categories = m_selectedCategories;
    query.modpacks = m_modpacks;
    query.serverSideOnly = m_serverSideOnly;
    query.offset = arg_offset;
    return query;
}

void ModBrowserModel::mf_applyHits(const QList<ModHit>& arg_parsed, int arg_offset)
{
    if(arg_offset > 0)
    {
        const qsizetype remaining = MAX_HITS - m_hits.size();
        const qsizetype take = qMax<qsizetype>(0, qMin<qsizetype>(remaining, arg_parsed.size()));
        if(take > 0)
        {
            beginInsertRows(QModelIndex(), m_hits.size(), m_hits.size() + static_cast<int>(take) - 1);
            for(qsizetype i = 0; i < take; ++i) m_hits.append(arg_parsed.at(i));
            endInsertRows();
        }
        else if(arg_parsed.isEmpty())
        {
            //An empty page past the reported total would otherwise loop
            m_totalHits = m_hits.size();
        }
    }
    else
    {
        if(!m_hits.isEmpty())
        {
            beginRemoveRows(QModelIndex(), 0, m_hits.size() - 1);
            m_hits.clear();
            endRemoveRows();
        }

        const qsizetype take = qMin<qsizetype>(MAX_HITS, arg_parsed.size());
        if(take > 0)
        {
            beginInsertRows(QModelIndex(), 0, static_cast<int>(take) - 1);
            m_hits = arg_parsed.mid(0, take);
            endInsertRows();
        }
    }

    emit statsChanged();
}

void ModBrowserModel::mf_resetCategories()
{
    mp_categories->reset();

    //Assigned directly so the reset doesn't start a search
    if(!m_selectedCategories.isEmpty())
    {
        m_selectedCategories.clear();
        emit selectedCategoriesChanged();
    }
}

QVariant ModBrowserModel::mf_valueFor(const ModHit& arg_hit, int arg_role) const
{
    switch(arg_role)
    {
        case PROJECT_ID_ROLE: return arg_hit.projectId;
        case SLUG_ROLE: return arg_hit.slug;
        case TITLE_ROLE: return arg_hit.title;
        case DESCRIPTION_ROLE: return arg_hit.description;
        case AUTHOR_ROLE: return arg_hit.author;
        case ICON_URL_ROLE: return arg_hit.iconUrl;
        case DOWNLOADS_ROLE: return arg_hit.downloads;
        case CATEGORIES_ROLE: return arg_hit.categories;
        case SOURCE_ROLE: return arg_hit.source;
        case WEBSITE_URL_ROLE: return arg_hit.websiteUrl;
        case DOWNLOADABLE_ROLE: return arg_hit.downloadable;
        default: return {};
    }
}
