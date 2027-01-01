//---------------------------------------------------------------------------
// Filename: ModUpdateChecker.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModUpdateChecker.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

#include "CurseForgeApi.h"
#include "InstalledModsModel.h"
#include "ModrinthApi.h"
#include "ModSidecar.h"
#include "ModSource.h"
#include "../core/Logging.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModUpdateChecker::ModUpdateChecker(InstalledModsModel* argp_installedModel, QObject* argp_parent)
    : QObject(argp_parent), mp_installedModel(argp_installedModel) {}

ModUpdateChecker::~ModUpdateChecker()
{
    if(mp_ticket) mp_ticket->cancel();
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void ModUpdateChecker::start()
{
    if(m_checking) return;

    m_queue.clear();
    const bool curseForgeKey = CurseForgeApi::hasApiKey();
    const int rows = mp_installedModel->totalCount();
    for(int i = 0; i < rows; ++i)
    {
        const QVariantMap mod = mp_installedModel->allModAt(i);
        const QString projectId = mod.value("projectId").toString();

        //Only jars matched to a source can be checked
        if(projectId.isEmpty()) continue;

        Task task;
        task.fileName = mod.value("fileName").toString();
        task.projectId = projectId;
        task.source = mod.value("source").toString();
        if(ModSource::isCurseForge(task.source) && !curseForgeKey) continue;

        m_queue.append(task);
    }

    if(m_queue.isEmpty()) return;

    m_sidecar = ModSidecar::read(mp_installedModel->contentDirPath());
    m_checking = true;
    emit checkingChanged();
    mf_pump();
}

void ModUpdateChecker::cancel()
{
    if(mp_ticket) mp_ticket->cancel();
    m_queue.clear();
    mf_finish();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
bool ModUpdateChecker::checking() const { return m_checking; }

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ModUpdateChecker::mf_pump()
{
    if(m_queue.isEmpty())
    {
        mf_finish();
        return;
    }

    m_current = m_queue.takeFirst();

    NetworkTicket* p_ticket = ModSource::fetchVersions(m_current.source, m_current.projectId, mp_installedModel->server());
    mp_ticket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this, &ModUpdateChecker::mf_onReply);
    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this](const QString& arg_error)
    {
        qCWarning(NETWORK) << "Update check failed for" << m_current.projectId << ":" << arg_error;
        mf_pump();
    });
}

ModUpdateChecker::UpdateResult ModUpdateChecker::evaluateReply(const QByteArray& arg_data,
                                                                const QString& arg_source,
                                                                const QString& arg_installedVersionId)
{
    UpdateResult result;
    if(ModSource::isCurseForge(arg_source))
    {
        bool ok = false;
        const QJsonObject newest = CurseForgeApi::newestFile(CurseForgeApi::data(arg_data, &ok).toArray());
        result.ok = ok;
        if(!ok) return result;

        result.latestVersionId = CurseForgeApi::idString(newest.value("id"));
        result.latestVersionName = newest.value("displayName").toString();
        result.hasUpdate = !result.latestVersionId.isEmpty()
                           && !arg_installedVersionId.isEmpty()
                           && arg_installedVersionId != result.latestVersionId;
        return result;
    }

    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(arg_data, &jsonError);
    if(jsonError.error != QJsonParseError::NoError || !doc.isArray()) return result;

    result.ok = true;
    const QJsonObject newest = ModrinthApi::newestVersion(doc.array());
    result.latestVersionId = newest.value("id").toString();
    result.latestVersionName = newest.value("version_number").toString();
    result.hasUpdate = !result.latestVersionId.isEmpty()
                       && !arg_installedVersionId.isEmpty()
                       && arg_installedVersionId != result.latestVersionId;
    return result;
}

void ModUpdateChecker::mf_onReply(const QByteArray& arg_data)
{
    //Compared against the version snapshot read at the start of the run
    const QString baseName = ModSidecar::baseFileName(m_current.fileName);
    const QString installedVersionId = m_sidecar.value(baseName).toObject().value("versionId").toString();

    const UpdateResult result = evaluateReply(arg_data, m_current.source, installedVersionId);
    if(!result.ok) mf_warnMalformed();
    else if(!result.latestVersionId.isEmpty())
        mp_installedModel->setUpdateInfo(m_current.fileName, result.latestVersionId,
                                         result.latestVersionName, result.hasUpdate);

    mf_pump();
}

void ModUpdateChecker::mf_finish()
{
    if(!m_checking) return;

    m_sidecar = {};
    m_checking = false;
    emit checkingChanged();
}

void ModUpdateChecker::mf_warnMalformed() const
{
    qCWarning(NETWORK) << "Update check for" << m_current.projectId << "returned malformed data";
}
