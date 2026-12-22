//---------------------------------------------------------------------------
// Filename: ModSearchLoader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModSearchLoader.h"
//---------------------------------------------------------------------------

#include "CurseForgeApi.h"
#include "ModSearchQuery.h"
#include "ModSource.h"
#include "../core/Logging.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModSearchLoader::ModSearchLoader(QObject* argp_parent)
    : QObject(argp_parent) {}

ModSearchLoader::~ModSearchLoader()
{
    if(mp_ticket) mp_ticket->cancel();
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void ModSearchLoader::fetch(const ModSearchQuery& arg_query, const QString& arg_source)
{
    const int generation = ++m_generation;
    const bool curseForge = ModSource::isCurseForge(arg_source);
    if(curseForge && !CurseForgeApi::hasApiKey())
    {
        mf_setLoading(false);
        emit errorOccurred(tr("Add a CurseForge API key in Settings to browse CurseForge"));
        return;
    }

    const QString url = curseForge ? arg_query.curseForgeUrl() : arg_query.modrinthUrl();

    //A new search replaces the previous request
    if(mp_ticket) mp_ticket->cancel();
    mf_setLoading(true);

    qCInfo(NETWORK) << ModSource::label(arg_source) << "search:" << url;
    NetworkTicket* p_ticket = ModSource::fetch(arg_source, url);
    p_ticket->setMaxRetries(ModSearchQuery::RETRIES);
    mp_ticket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this,
                     [this, generation, arg_source, offset = arg_query.offset](const QByteArray& arg_data)
    {
        if(generation != m_generation) return;
        mf_setLoading(false);

        bool ok = false;
        const ModSearchPage page = ModBrowserReplies::searchPage(arg_data, arg_source, &ok);
        if(ok) emit pageReady(page, offset);
        else emit errorOccurred(tr("%1 search returned malformed data").arg(ModSource::label(arg_source)));
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this,
                     [this, generation, arg_source](const QString& arg_error)
    {
        if(generation != m_generation) return;
        mf_setLoading(false);
        emit errorOccurred(tr("%1 search failed: %2").arg(ModSource::label(arg_source), arg_error));
    });
}

void ModSearchLoader::cancel()
{
    ++m_generation;
    if(mp_ticket) mp_ticket->cancel();
    mf_setLoading(false);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
bool ModSearchLoader::loading() const { return m_loading; }

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ModSearchLoader::mf_setLoading(bool arg_loading)
{
    if(arg_loading == m_loading) return;

    m_loading = arg_loading;
    emit loadingChanged();
}
