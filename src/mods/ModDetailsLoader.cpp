//---------------------------------------------------------------------------
// Filename: ModDetailsLoader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModDetailsLoader.h"
//---------------------------------------------------------------------------

#include <QJsonObject>
#include <QUrl>

#include "CurseForgeApi.h"
#include "ModBrowserReplies.h"
#include "ModrinthApi.h"
#include "ModSource.h"
#include "../core/Logging.h"
#include "../network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModDetailsLoader::ModDetailsLoader(QObject* argp_parent)
    : QObject(argp_parent) {}

ModDetailsLoader::~ModDetailsLoader()
{
    cancel();
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void ModDetailsLoader::fetch(const QString& arg_projectIdOrSlug, const QString& arg_source)
{
    cancel();
    if(ModSource::isCurseForge(arg_source)) mf_fetchCurseForge(arg_projectIdOrSlug);
    else mf_fetchModrinth(arg_projectIdOrSlug);
}

void ModDetailsLoader::cancel()
{
    if(mp_ticket) mp_ticket->cancel();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ModDetailsLoader::mf_fetchModrinth(const QString& arg_key)
{
    const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(arg_key));
    const QUrl url(ModrinthApi::url("/project/" + encoded));

    qCInfo(NETWORK) << "Modrinth project details:" << url.toString();
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(url.toString(QUrl::FullyEncoded));
    mp_ticket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this, [this, arg_key](const QByteArray& arg_data)
    {
        bool ok = false;
        const QVariantMap details = ModBrowserReplies::modrinthDetails(arg_data, &ok);
        if(ok) emit ready(arg_key, details);
        else emit errorOccurred(tr("Modrinth project details returned malformed data"));
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this](const QString& arg_error)
    {
        emit errorOccurred(tr("Modrinth details failed: %1").arg(arg_error));
    });
}

void ModDetailsLoader::mf_fetchCurseForge(const QString& arg_key)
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
    mp_ticket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this, [this, arg_key, encoded](const QByteArray& arg_data)
    {
        bool ok = false;
        const QJsonObject mod = CurseForgeApi::data(arg_data, &ok).toObject();
        if(!ok || mod.isEmpty())
        {
            emit errorOccurred(tr("CurseForge project details returned malformed data"));
            return;
        }

        const QVariantMap details = ModBrowserReplies::curseForgeHit(mod).toMap();
        NetworkTicket* p_descriptionTicket = CurseForgeApi::get(CurseForgeApi::url("/v1/mods/" + encoded + "/description"));
        mp_ticket = p_descriptionTicket;

        QObject::connect(p_descriptionTicket, &NetworkTicket::done, this,
                         [this, arg_key, details](const QByteArray& arg_description)
        {
            bool descriptionOk = false;
            QVariantMap merged = details;
            const QString html = CurseForgeApi::data(arg_description, &descriptionOk).toString();
            if(descriptionOk) merged["bodyHtml"] = html;
            emit ready(arg_key, merged);
        });

        //The summary still beats an empty page
        QObject::connect(p_descriptionTicket, &NetworkTicket::failed, this,
                         [this, arg_key, details](const QString&)
        {
            emit ready(arg_key, details);
        });
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this](const QString& arg_error)
    {
        emit errorOccurred(tr("CurseForge details failed: %1").arg(arg_error));
    });
}
