//---------------------------------------------------------------------------
// Filename: ModCategoryLoader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModCategoryLoader.h"
//---------------------------------------------------------------------------

#include <QUrl>
#include <QUrlQuery>
#include <QVariantMap>

#include "CurseForgeApi.h"
#include "ModBrowserReplies.h"
#include "ModrinthApi.h"
#include "ModSearchQuery.h"
#include "ModSource.h"
#include "../core/Logging.h"
#include "../network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModCategoryLoader::ModCategoryLoader(QObject* argp_parent)
    : QObject(argp_parent) {}

ModCategoryLoader::~ModCategoryLoader()
{
    if(mp_ticket) mp_ticket->cancel();
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void ModCategoryLoader::fetch(const QString& arg_source, const QString& arg_projectType, int arg_curseForgeClassId)
{
    const bool curseForge = ModSource::isCurseForge(arg_source);
    const QString key = arg_source + ':' + arg_projectType;
    if(key == m_key && (m_loading || !m_categories.isEmpty())) return;
    if(curseForge && !CurseForgeApi::hasApiKey()) return;

    if(mp_ticket) mp_ticket->cancel();

    m_key = key;
    m_loading = true;
    emit changed();

    NetworkTicket* p_ticket = nullptr;
    if(curseForge)
    {
        QUrl url(CurseForgeApi::url("/v1/categories"));
        QUrlQuery query;
        query.addQueryItem("gameId", QString::number(CurseForgeApi::GAME_ID));
        query.addQueryItem("classId", QString::number(arg_curseForgeClassId));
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
    p_ticket->setMaxRetries(ModSearchQuery::RETRIES);
    mp_ticket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this,
                     [this, key, arg_source, arg_projectType, curseForge](const QByteArray& arg_data)
    {
        if(key != m_key) return;

        bool ok = false;
        const QVariantList categories =
            curseForge ? ModBrowserReplies::curseForgeCategories(arg_data, &ok)
                       : ModBrowserReplies::modrinthCategories(arg_data, arg_projectType, &ok);
        m_loading = false;
        if(ok) m_categories = categories;
        else m_key.clear();
        emit changed();
        if(!ok) emit errorOccurred(tr("%1 categories returned malformed data").arg(ModSource::label(arg_source)));
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this, key, arg_source](const QString& arg_error)
    {
        if(key != m_key) return;

        //Forgetting the key lets the next fetch retry
        m_key.clear();
        m_loading = false;
        emit changed();
        emit errorOccurred(tr("%1 categories failed: %2").arg(ModSource::label(arg_source), arg_error));
    });
}

void ModCategoryLoader::reset()
{
    //Cleared first so a reply still in flight is ignored
    const bool hadState = !m_categories.isEmpty() || m_loading || !m_key.isEmpty();
    m_categories.clear();
    m_key.clear();
    m_loading = false;
    if(mp_ticket) mp_ticket->cancel();
    if(hadState) emit changed();
}

QString ModCategoryLoader::displayName(const QString& arg_name) const
{
    //CurseForge filters by id, so look up the loaded name first
    for(const QVariant& value : m_categories)
    {
        const QVariantMap category = value.toMap();
        if(category.value("name").toString() == arg_name) return category.value("displayName").toString();
    }
    return ModBrowserReplies::displayName(arg_name);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QVariantList ModCategoryLoader::categories() const { return m_categories; }
bool ModCategoryLoader::loading() const { return m_loading; }
