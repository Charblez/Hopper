//---------------------------------------------------------------------------
// Filename: ModBrowserModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModBrowserModel.h"
//---------------------------------------------------------------------------

#include <algorithm>
#include <utility>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

#include "CurseForgeApi.h"
#include "ModrinthApi.h"
#include "../core/Logging.h"
#include "../core/SettingsManager.h"
#include "../network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModBrowserModel::ModBrowserModel(QObject* argp_parent)
    : QAbstractListModel(argp_parent)
{
    //Removing the key falls back to Modrinth
    AppSettings* p_settings = SettingsManager::instance().appSettings();
    QObject::connect(p_settings, &AppSettings::curseForgeApiKeyChanged, this, [this]()
    {
        if(mf_isCurseForge() && !CurseForgeApi::hasApiKey())
            setSource(QString::fromLatin1(ModrinthApi::SOURCE_NAME));
    });
}

ModBrowserModel::~ModBrowserModel()
{
    mf_cancelRequests();
    if(mp_categoriesTicket) mp_categoriesTicket->cancel();
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ModBrowserModel::search()
{
    ++m_searchGeneration;
    mf_fetch(0, m_searchGeneration);
}

void ModBrowserModel::loadMore()
{
    if(m_loading || !hasMore()) return;

    ++m_searchGeneration;
    mf_fetch(m_hits.size(), m_searchGeneration);
}

void ModBrowserModel::clear()
{
    ++m_searchGeneration;
    m_offset = 0;
    m_totalHits = 0;

    mf_cancelRequests();
    mf_setLoading(false);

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
    return mf_mapFor(m_hits.at(arg_row));
}

void ModBrowserModel::fetchProjectDetails(const QString& arg_projectIdOrSlug, const QString& arg_source)
{
    const QString key = arg_projectIdOrSlug.trimmed();
    if(key.isEmpty()) return;

    if(mp_detailTicket) mp_detailTicket->cancel();

    const QString source = arg_source.isEmpty() ? m_source : arg_source;
    if(source == QLatin1String(CurseForgeApi::SOURCE_NAME)) mf_fetchCurseForgeDetails(key);
    else mf_fetchModrinthDetails(key);
}

void ModBrowserModel::fetchCategories()
{
    const QString categoriesKey = mf_categoriesKey();
    if(categoriesKey == m_categoriesType && (m_categoriesLoading || !m_categories.isEmpty())) return;
    if(mf_isCurseForge() && !CurseForgeApi::hasApiKey()) return;

    if(mp_categoriesTicket) mp_categoriesTicket->cancel();

    m_categoriesType = categoriesKey;
    m_categoriesLoading = true;
    emit categoriesChanged();

    NetworkTicket* p_ticket = nullptr;
    const bool curseForge = mf_isCurseForge();
    if(curseForge)
    {
        QUrl url(CurseForgeApi::url("/v1/categories"));
        QUrlQuery query;
        query.addQueryItem("gameId", QString::number(CurseForgeApi::GAME_ID));
        query.addQueryItem("classId", QString::number(CurseForgeApi::classId(mp_server ? mp_server->flavorInfo()
                                                                                        : FlavorInfo(),
                                                                             m_modpacks)));
        url.setQuery(query);

        qCInfo(NETWORK) << "CurseForge categories:" << url.toString();
        p_ticket = CurseForgeApi::get(url.toString(QUrl::FullyEncoded));
    }
    else
    {
        const QUrl url(ModrinthApi::url("/tag/category"));

        qCInfo(NETWORK) << "Modrinth categories:" << url.toString();
        p_ticket = NetworkAccessManager::instance().fetchData(url.toString(QUrl::FullyEncoded));
    }
    p_ticket->setMaxRetries(SEARCH_RETRIES);
    mp_categoriesTicket = p_ticket;

    const QString projectType = mf_projectType();
    QObject::connect(p_ticket, &NetworkTicket::done, this,
                     [this, categoriesKey, projectType, curseForge](const QByteArray& arg_data)
    {
        if(categoriesKey != m_categoriesType) return;
        if(curseForge) mf_handleCurseForgeCategoriesReply(arg_data);
        else mf_handleCategoriesReply(arg_data, projectType);
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this, categoriesKey](const QString& arg_error)
    {
        if(categoriesKey != m_categoriesType) return;

        //Forgetting the key lets the next fetch retry
        m_categoriesType.clear();
        m_categoriesLoading = false;
        emit categoriesChanged();
        emit errorOccurred(tr("%1 categories failed: %2").arg(mf_sourceLabel(), arg_error));
    });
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
    //CurseForge filters by id, so look up the loaded name first
    for(const QVariant& value : m_categories)
    {
        const QVariantMap category = value.toMap();
        if(category.value("name").toString() == arg_name) return category.value("displayName").toString();
    }
    return mf_displayName(arg_name);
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
    return mf_modrinthSearchUrl(arg_offset);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ModBrowserModel::server() const { return mp_server; }
QString ModBrowserModel::searchText() const { return m_searchText; }
bool ModBrowserModel::loading() const { return m_loading; }
bool ModBrowserModel::hasMore() const { return m_hits.size() < m_totalHits; }
int ModBrowserModel::totalHits() const { return m_totalHits; }
QVariantList ModBrowserModel::categories() const { return m_categories; }
bool ModBrowserModel::categoriesLoading() const { return m_categoriesLoading; }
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
    const QString source = arg_source == QLatin1String(CurseForgeApi::SOURCE_NAME)
                               ? QString::fromLatin1(CurseForgeApi::SOURCE_NAME)
                               : QString::fromLatin1(ModrinthApi::SOURCE_NAME);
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
void ModBrowserModel::mf_fetch(int arg_offset, int arg_generation)
{
    const bool curseForge = mf_isCurseForge();
    if(curseForge && !CurseForgeApi::hasApiKey())
    {
        mf_setLoading(false);
        emit errorOccurred(tr("Add a CurseForge API key in Settings to browse CurseForge"));
        return;
    }

    const QString url = curseForge ? mf_curseForgeSearchUrl(arg_offset) : mf_modrinthSearchUrl(arg_offset);
    m_offset = arg_offset;

    //A new search replaces the previous request
    if(mp_searchTicket) mp_searchTicket->cancel();
    mf_setLoading(true);

    qCInfo(NETWORK) << mf_sourceLabel() << "search:" << url;
    NetworkTicket* p_ticket = curseForge ? CurseForgeApi::get(url)
                                         : NetworkAccessManager::instance().fetchData(url);
    p_ticket->setMaxRetries(SEARCH_RETRIES);
    mp_searchTicket = p_ticket;

    const QString source = m_source;
    QObject::connect(p_ticket, &NetworkTicket::done, this,
                     [this, arg_offset, arg_generation, source](const QByteArray& arg_data)
    {
        if(arg_generation != m_searchGeneration) return;
        mf_handleReply(arg_data, arg_offset, source);
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this,
                     [this, arg_generation](const QString& arg_error)
    {
        if(arg_generation != m_searchGeneration) return;
        mf_setLoading(false);
        emit errorOccurred(tr("%1 search failed: %2").arg(mf_sourceLabel(), arg_error));
    });
}

QString ModBrowserModel::mf_modrinthSearchUrl(int arg_offset) const
{
    //Results are limited to the server's loader and game version
    QUrl url(ModrinthApi::url("/search"));
    QUrlQuery query;

    //Modrinth rejects an empty query item, while an omitted one returns the
    //most relevant results for the facets
    const QString searchText = m_searchText.trimmed();
    if(!searchText.isEmpty())
    {
        static const QRegularExpression whitespace("\\s");
        QString apiSearchText = searchText;
        if(searchText.contains(whitespace))
        {
            apiSearchText.remove('"');
            apiSearchText = '"' + apiSearchText.simplified() + '"';
        }
        query.addQueryItem("query", apiSearchText);
    }
    query.addQueryItem("limit", QString::number(PAGE_SIZE));
    query.addQueryItem("offset", QString::number(arg_offset));
    query.addQueryItem("index", "relevance");

    const FlavorInfo flavorInfo = mp_server ? mp_server->flavorInfo() : FlavorInfo();
    QStringList facetGroups;
    facetGroups << QString("[\"project_type:%1\"]").arg(mf_projectType());

    const QStringList loaders = ModrinthApi::loaderNames(flavorInfo);
    if(!loaders.isEmpty())
    {
        QStringList loaderFilters;
        for(const QString& loader : loaders) loaderFilters << QString("\"categories:%1\"").arg(loader);
        facetGroups << ("[" + loaderFilters.join(",") + "]");
    }

    const QString gameVersion = mp_server ? mp_server->versionInfo().version : QString();
    if(!gameVersion.isEmpty()) facetGroups << QString("[\"versions:%1\"]").arg(gameVersion);

    //Exclude client-only mods and plugins when server-side filtering is enabled;
    //modpacks skip this facet since the pack installer already filters out client-only files
    if(m_serverSideOnly && !m_modpacks)
        facetGroups << QStringLiteral("[\"server_side:required\",\"server_side:optional\"]");

    //One group per category, so results match all of them
    for(const QString& category : m_selectedCategories)
        facetGroups << QString("[\"categories:%1\"]").arg(category);

    query.addQueryItem("facets", "[" + facetGroups.join(",") + "]");
    url.setQuery(query);

    return url.toString(QUrl::FullyEncoded);
}

QString ModBrowserModel::mf_curseForgeSearchUrl(int arg_offset) const
{
    const FlavorInfo flavorInfo = mp_server ? mp_server->flavorInfo() : FlavorInfo();

    QUrl url(CurseForgeApi::url("/v1/mods/search"));
    QUrlQuery query;
    query.addQueryItem("gameId", QString::number(CurseForgeApi::GAME_ID));
    query.addQueryItem("classId", QString::number(CurseForgeApi::classId(flavorInfo, m_modpacks)));

    const QString searchText = m_searchText.trimmed();
    if(!searchText.isEmpty()) query.addQueryItem("searchFilter", searchText.simplified());

    //Plugins carry loose version tags, so only mods and packs filter by them
    const int loaderType = CurseForgeApi::modLoaderType(flavorInfo);
    const QString gameVersion = mp_server ? mp_server->versionInfo().version : QString();
    if(loaderType > 0)
    {
        if(!gameVersion.isEmpty()) query.addQueryItem("gameVersion", gameVersion);
        query.addQueryItem("modLoaderType", QString::number(loaderType));
    }

    if(!m_selectedCategories.isEmpty())
        query.addQueryItem("categoryIds", "[" + m_selectedCategories.join(",") + "]");

    //CurseForge API v1 /v1/mods/search has no server-side environment filter
    //parameter (its "Server Utility" category is a narrow topic tag that would
    //exclude regular gameplay mods), so m_serverSideOnly only applies to Modrinth.
    query.addQueryItem("sortField", "2");
    query.addQueryItem("sortOrder", "desc");
    query.addQueryItem("index", QString::number(arg_offset));
    query.addQueryItem("pageSize", QString::number(PAGE_SIZE));
    url.setQuery(query);

    return url.toString(QUrl::FullyEncoded);
}

void ModBrowserModel::mf_handleReply(const QByteArray& arg_data, int arg_offset, const QString& arg_source)
{
    mf_setLoading(false);

    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);
    if(jsonError.error != QJsonParseError::NoError || !doc.isObject())
    {
        emit errorOccurred(tr("%1 search returned malformed data").arg(mf_sourceLabel()));
        return;
    }

    const QJsonObject obj = doc.object();
    QList<ModHit> parsed;

    if(arg_source == QLatin1String(CurseForgeApi::SOURCE_NAME))
    {
        const QJsonArray mods = obj.value("data").toArray();
        const int totalCount = obj.value("pagination").toObject().value("totalCount").toInt();

        //CurseForge can't page past its result window
        m_totalHits = qMin(totalCount, CurseForgeApi::MAX_RESULT_WINDOW);

        parsed.reserve(mods.size());
        for(const QJsonValue& value : mods)
        {
            const ModHit hit = mf_curseForgeHit(value.toObject());
            if(!hit.projectId.isEmpty()) parsed.append(hit);
        }
    }
    else
    {
        const QJsonArray hits = obj.value("hits").toArray();
        m_totalHits = obj.value("total_hits").toInt();

        parsed.reserve(hits.size());
        for(const QJsonValue& value : hits)
        {
            const QJsonObject hitObject = value.toObject();
            ModHit hit;
            hit.projectId = hitObject.value("project_id").toString();
            hit.slug = hitObject.value("slug").toString();
            hit.title = hitObject.value("title").toString();
            hit.description = hitObject.value("description").toString();
            hit.author = hitObject.value("author").toString();
            hit.iconUrl = hitObject.value("icon_url").toString();
            hit.downloads = static_cast<qint64>(hitObject.value("downloads").toDouble());
            hit.source = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
            hit.websiteUrl = mf_modrinthUrl(hitObject.value("project_type").toString(),
                                            hit.slug.isEmpty() ? hit.projectId : hit.slug);

            QStringList categories;
            for(const QJsonValue& category : hitObject.value("display_categories").toArray())
                categories << mf_displayName(category.toString());
            hit.categories = categories.join(", ");

            if(!hit.projectId.isEmpty()) parsed.append(hit);
        }
    }

    mf_applyHits(parsed, arg_offset);
}

void ModBrowserModel::mf_applyHits(const QList<ModHit>& arg_parsed, int arg_offset)
{
    if(arg_offset > 0)
    {
        if(!arg_parsed.isEmpty())
        {
            beginInsertRows(QModelIndex(), m_hits.size(), m_hits.size() + arg_parsed.size() - 1);
            m_hits.append(arg_parsed);
            endInsertRows();
        }
        else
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

        if(!arg_parsed.isEmpty())
        {
            beginInsertRows(QModelIndex(), 0, arg_parsed.size() - 1);
            m_hits = arg_parsed;
            endInsertRows();
        }
    }

    emit statsChanged();
}

void ModBrowserModel::mf_fetchModrinthDetails(const QString& arg_key)
{
    const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(arg_key));
    const QUrl url(ModrinthApi::url("/project/" + encoded));

    qCInfo(NETWORK) << "Modrinth project details:" << url.toString();
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(url.toString(QUrl::FullyEncoded));
    mp_detailTicket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this, [this, arg_key](const QByteArray& arg_data)
    {
        mf_handleProjectDetailsReply(arg_data, arg_key);
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this](const QString& arg_error)
    {
        emit errorOccurred(tr("Modrinth details failed: %1").arg(arg_error));
    });
}

void ModBrowserModel::mf_fetchCurseForgeDetails(const QString& arg_key)
{
    if(!CurseForgeApi::hasApiKey())
    {
        emit errorOccurred(tr("Add a CurseForge API key in Settings to load CurseForge details"));
        return;
    }

    //The project, then its HTML description; both answer as one update
    const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(arg_key));
    const QString modUrl = CurseForgeApi::url("/v1/mods/" + encoded);

    qCInfo(NETWORK) << "CurseForge project details:" << modUrl;
    NetworkTicket* p_ticket = CurseForgeApi::get(modUrl);
    mp_detailTicket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this, [this, arg_key, encoded](const QByteArray& arg_data)
    {
        bool ok = false;
        const QJsonObject mod = CurseForgeApi::data(arg_data, &ok).toObject();
        if(!ok || mod.isEmpty())
        {
            emit errorOccurred(tr("CurseForge project details returned malformed data"));
            return;
        }

        const QVariantMap details = mf_mapFor(mf_curseForgeHit(mod));
        NetworkTicket* p_descriptionTicket = CurseForgeApi::get(CurseForgeApi::url("/v1/mods/" + encoded + "/description"));
        mp_detailTicket = p_descriptionTicket;

        QObject::connect(p_descriptionTicket, &NetworkTicket::done, this,
                         [this, arg_key, details](const QByteArray& arg_description)
        {
            bool descriptionOk = false;
            QVariantMap merged = details;
            const QString html = CurseForgeApi::data(arg_description, &descriptionOk).toString();
            if(descriptionOk) merged["bodyHtml"] = html;
            emit projectDetailsReady(arg_key, merged);
        });

        //The summary still beats an empty page
        QObject::connect(p_descriptionTicket, &NetworkTicket::failed, this,
                         [this, arg_key, details](const QString&)
        {
            emit projectDetailsReady(arg_key, details);
        });
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this](const QString& arg_error)
    {
        emit errorOccurred(tr("CurseForge details failed: %1").arg(arg_error));
    });
}

void ModBrowserModel::mf_handleProjectDetailsReply(const QByteArray& arg_data, const QString& arg_projectIdOrSlug)
{
    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);
    if(jsonError.error != QJsonParseError::NoError || !doc.isObject())
    {
        emit errorOccurred(tr("Modrinth project details returned malformed data"));
        return;
    }

    const QJsonObject obj = doc.object();
    QVariantMap details;
    details["projectId"] = obj.value("id").toString();
    details["slug"] = obj.value("slug").toString();
    details["title"] = obj.value("title").toString();
    details["description"] = obj.value("description").toString();
    details["body"] = obj.value("body").toString();
    details["iconUrl"] = obj.value("icon_url").toString();
    details["downloads"] = static_cast<qint64>(obj.value("downloads").toDouble());
    details["source"] = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
    details["websiteUrl"] = mf_modrinthUrl(obj.value("project_type").toString(),
                                           obj.value("slug").toString().isEmpty() ? obj.value("id").toString()
                                                                                  : obj.value("slug").toString());

    QStringList categories;
    for(const QJsonValue& category : obj.value("categories").toArray())
        categories << mf_displayName(category.toString());
    details["categories"] = categories.join(", ");

    emit projectDetailsReady(arg_projectIdOrSlug, details);
}

void ModBrowserModel::mf_handleCategoriesReply(const QByteArray& arg_data, const QString& arg_projectType)
{
    m_categoriesLoading = false;

    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);
    if(jsonError.error != QJsonParseError::NoError || !doc.isArray())
    {
        m_categoriesType.clear();
        emit categoriesChanged();
        emit errorOccurred(tr("Modrinth categories returned malformed data"));
        return;
    }

    struct CategoryTag
    {
        QString name;
        QString header;
        QString icon;
    };

    //Plugins share the mod tags on Modrinth, so fall back to those
    const QJsonArray tags = doc.array();
    QList<CategoryTag> matched;
    for(const QString& type : {arg_projectType, QStringLiteral("mod")})
    {
        for(const QJsonValue& value : tags)
        {
            const QJsonObject tagObject = value.toObject();
            if(tagObject.value("project_type").toString() != type) continue;

            CategoryTag tag;
            tag.name = tagObject.value("name").toString();
            tag.header = tagObject.value("header").toString();
            tag.icon = tagObject.value("icon").toString();
            if(!tag.name.isEmpty()) matched.append(tag);
        }

        if(!matched.isEmpty()) break;
    }

    //Grouped by header, alphabetical within each group
    std::stable_sort(matched.begin(), matched.end(), [](const CategoryTag& arg_a, const CategoryTag& arg_b)
    {
        if(arg_a.header != arg_b.header) return arg_a.header < arg_b.header;
        return arg_a.name < arg_b.name;
    });

    m_categories.clear();
    for(const CategoryTag& tag : matched)
    {
        QVariantMap map;
        map["name"] = tag.name;
        map["displayName"] = mf_displayName(tag.name);
        map["header"] = tag.header;
        map["headerName"] = mf_displayName(tag.header);
        map["iconUrl"] = mf_iconDataUrl(tag.icon);
        m_categories.append(map);
    }

    emit categoriesChanged();
}

void ModBrowserModel::mf_handleCurseForgeCategoriesReply(const QByteArray& arg_data)
{
    m_categoriesLoading = false;

    bool ok = false;
    const QJsonArray items = CurseForgeApi::data(arg_data, &ok).toArray();
    if(!ok)
    {
        m_categoriesType.clear();
        emit categoriesChanged();
        emit errorOccurred(tr("CurseForge categories returned malformed data"));
        return;
    }

    //Filtered by id; the coloured PNG icons don't tint, so none are shown
    QList<QVariantMap> matched;
    for(const QJsonValue& value : items)
    {
        const QJsonObject category = value.toObject();
        if(category.value("isClass").toBool()) continue;

        const QString id = CurseForgeApi::idString(category.value("id"));
        const QString name = category.value("name").toString();
        if(id.isEmpty() || name.isEmpty()) continue;

        QVariantMap map;
        map["name"] = id;
        map["displayName"] = name;
        map["header"] = QString();
        map["headerName"] = QString();
        map["iconUrl"] = QString();
        matched.append(map);
    }

    std::stable_sort(matched.begin(), matched.end(), [](const QVariantMap& arg_a, const QVariantMap& arg_b)
    {
        return arg_a.value("displayName").toString().compare(arg_b.value("displayName").toString(),
                                                              Qt::CaseInsensitive) < 0;
    });

    m_categories.clear();
    for(const QVariantMap& map : std::as_const(matched)) m_categories.append(map);

    emit categoriesChanged();
}

void ModBrowserModel::mf_resetCategories()
{
    //Cleared first so a reply still in flight is ignored
    const bool hadCategories = !m_categories.isEmpty() || m_categoriesLoading || !m_categoriesType.isEmpty();
    m_categories.clear();
    m_categoriesType.clear();
    m_categoriesLoading = false;
    if(mp_categoriesTicket) mp_categoriesTicket->cancel();
    if(hadCategories) emit categoriesChanged();

    //Assigned directly so the reset doesn't start a search
    if(!m_selectedCategories.isEmpty())
    {
        m_selectedCategories.clear();
        emit selectedCategoriesChanged();
    }
}

QString ModBrowserModel::mf_projectType() const
{
    if(m_modpacks) return QStringLiteral("modpack");
    return ModrinthApi::projectType(mp_server ? mp_server->flavorInfo() : FlavorInfo());
}

QString ModBrowserModel::mf_categoriesKey() const
{
    return m_source + ':' + mf_projectType();
}

QString ModBrowserModel::mf_sourceLabel() const
{
    return mf_isCurseForge() ? QStringLiteral("CurseForge") : QStringLiteral("Modrinth");
}

bool ModBrowserModel::mf_isCurseForge() const
{
    return m_source == QLatin1String(CurseForgeApi::SOURCE_NAME);
}

void ModBrowserModel::mf_setLoading(bool arg_loading)
{
    if(arg_loading == m_loading) return;

    m_loading = arg_loading;
    emit loadingChanged();
}

void ModBrowserModel::mf_cancelRequests()
{
    if(mp_searchTicket) mp_searchTicket->cancel();
    if(mp_detailTicket) mp_detailTicket->cancel();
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

QVariantMap ModBrowserModel::mf_mapFor(const ModHit& arg_hit) const
{
    QVariantMap map;
    map["projectId"] = arg_hit.projectId;
    map["slug"] = arg_hit.slug;
    map["title"] = arg_hit.title;
    map["description"] = arg_hit.description;
    map["author"] = arg_hit.author;
    map["iconUrl"] = arg_hit.iconUrl;
    map["downloads"] = arg_hit.downloads;
    map["categories"] = arg_hit.categories;
    map["source"] = arg_hit.source;
    map["websiteUrl"] = arg_hit.websiteUrl;
    map["downloadable"] = arg_hit.downloadable;
    return map;
}

QString ModBrowserModel::mf_displayName(const QString& arg_name)
{
    QString name = arg_name.trimmed();
    name.replace('-', ' ');
    name.replace('_', ' ');
    if(!name.isEmpty()) name[0] = name.at(0).toUpper();
    return name;
}

QString ModBrowserModel::mf_iconDataUrl(const QString& arg_svg)
{
    if(arg_svg.trimmed().isEmpty()) return {};

    QString svg = arg_svg;
    svg.replace("currentColor", "#FFFFFF");
    return QStringLiteral("data:image/svg+xml;base64,") + QString::fromLatin1(svg.toUtf8().toBase64());
}

ModBrowserModel::ModHit ModBrowserModel::mf_curseForgeHit(const QJsonObject& arg_mod)
{
    ModHit hit;
    hit.projectId = CurseForgeApi::idString(arg_mod.value("id"));
    hit.slug = arg_mod.value("slug").toString();
    hit.title = arg_mod.value("name").toString();
    hit.description = arg_mod.value("summary").toString();
    hit.iconUrl = arg_mod.value("logo").toObject().value("thumbnailUrl").toString();
    hit.downloads = static_cast<qint64>(arg_mod.value("downloadCount").toDouble());
    hit.source = QString::fromLatin1(CurseForgeApi::SOURCE_NAME);
    hit.websiteUrl = CurseForgeApi::projectUrl(arg_mod);

    //Null means the author never chose, which CurseForge treats as allowed
    const QJsonValue distribution = arg_mod.value("allowModDistribution");
    hit.downloadable = !distribution.isBool() || distribution.toBool();

    const QJsonArray authors = arg_mod.value("authors").toArray();
    if(!authors.isEmpty()) hit.author = authors.first().toObject().value("name").toString();

    QStringList categories;
    for(const QJsonValue& category : arg_mod.value("categories").toArray())
    {
        const QString name = category.toObject().value("name").toString();
        if(!name.isEmpty() && !categories.contains(name)) categories << name;
    }
    hit.categories = categories.join(", ");

    return hit;
}

QString ModBrowserModel::mf_modrinthUrl(const QString& arg_projectType, const QString& arg_slugOrId)
{
    if(arg_slugOrId.isEmpty()) return {};

    const QString type = arg_projectType.isEmpty() ? QStringLiteral("project") : arg_projectType;
    return QStringLiteral("https://modrinth.com/") + type + '/' + QString::fromUtf8(QUrl::toPercentEncoding(arg_slugOrId));
}
