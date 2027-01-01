//---------------------------------------------------------------------------
// Filename: ModMetadataEnricher.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModMetadataEnricher.h"
//---------------------------------------------------------------------------

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

#include <memory>
#include <utility>

#include "InstalledModsModel.h"
#include "ModrinthApi.h"
#include "ModSidecar.h"
#include "ModSource.h"
#include "../core/Logging.h"
#include "../network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModMetadataEnricher::ModMetadataEnricher(InstalledModsModel* argp_installedModel, QObject* argp_parent)
    : QObject(argp_parent), mp_installedModel(argp_installedModel) {}

ModMetadataEnricher::~ModMetadataEnricher()
{
    ++m_generation;
    if(mp_ticket) mp_ticket->cancel();
    mf_cancelWorker(true);
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void ModMetadataEnricher::schedule()
{
    if(m_busy || m_scheduled || !mp_installedModel->server()) return;

    m_scheduled = true;
    QTimer::singleShot(0, this, [this]()
    {
        m_scheduled = false;
        mf_start();
    });
}

void ModMetadataEnricher::reset()
{
    ++m_generation;
    if(mp_ticket) mp_ticket->cancel();
    mf_cancelWorker(false);
    mf_endRun(false);
    m_attemptedFiles.clear();
    m_attemptedOrder.clear();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ModMetadataEnricher::mf_start()
{
    if(m_busy || !mp_installedModel->server()) return;

    QList<Candidate> candidates;
    const int rows = mp_installedModel->totalCount();
    for(int i = 0; i < rows; ++i)
    {
        const QVariantMap mod = mp_installedModel->allModAt(i);

        //CurseForge installs keep their own metadata
        if(ModSource::isCurseForge(mod.value("source").toString())) continue;

        const bool incomplete = mod.value("projectId").toString().isEmpty()
                                || mod.value("slug").toString().isEmpty()
                                || mod.value("iconUrl").toString().isEmpty()
                                || mod.value("description").toString().isEmpty();
        if(!incomplete) continue;

        const QString baseName = mod.value("baseFileName").toString();
        const QFileInfo info(mod.value("filePath").toString());
        if(baseName.isEmpty() || !info.isFile()) continue;

        //Each file version is only looked up once per session
        const QString attemptKey = QStringLiteral("%1|%2|%3|%4")
                                       .arg(info.absoluteFilePath(),
                                            QString::number(info.size()),
                                            QString::number(info.lastModified().toMSecsSinceEpoch()),
                                            baseName);
        if(m_attemptedFiles.contains(attemptKey)) continue;

        Candidate candidate;
        candidate.baseFileName = baseName;
        candidate.filePath = info.absoluteFilePath();
        candidate.attemptKey = attemptKey;
        candidates.append(candidate);
        mf_recordAttempt(attemptKey);
        m_runAttemptKeys.insert(attemptKey);
    }

    if(candidates.isEmpty()) return;

    m_busy = true;
    const int generation = ++m_generation;
    mf_cancelWorker(false);
    auto cancel = std::make_shared<std::atomic_bool>(false);
    m_hashCancel = cancel;

    //Jars are hashed off the UI thread with cooperative cancellation
    auto p_hashed = std::make_shared<QList<Candidate>>();
    QThread* p_worker = QThread::create([candidates, cancel, p_hashed]()
    {
        QByteArray chunk(64 * 1024, Qt::Uninitialized);
        for(Candidate candidate : candidates)
        {
            if(cancel->load(std::memory_order_relaxed)) return;
            QFile file(candidate.filePath);
            if(!file.open(QIODevice::ReadOnly)) continue;
            QCryptographicHash hasher(QCryptographicHash::Sha1);
            bool readOk = true;
            while(!file.atEnd() && !cancel->load(std::memory_order_relaxed))
            {
                const qint64 n = file.read(chunk.data(), chunk.size());
                if(n < 0) { readOk = false; break; }
                if(n > 0) hasher.addData(QByteArrayView(chunk.constData(), n));
            }
            if(cancel->load(std::memory_order_relaxed)) return;
            if(!readOk) continue;
            candidate.sha1 = QString::fromLatin1(hasher.result().toHex());
            if(!candidate.sha1.isEmpty()) p_hashed->append(candidate);
        }
    });

    mp_hashWorker = p_worker;
    const qsizetype candidateCount = candidates.size();
    QObject::connect(p_worker, &QThread::finished, this, [this, p_worker, cancel, p_hashed, generation, candidateCount]()
    {
        if(mp_hashWorker == p_worker) mp_hashWorker = nullptr;
        if(m_hashCancel == cancel) m_hashCancel.reset();
        if(cancel->load(std::memory_order_relaxed)) return;
        if(p_hashed->size() < candidateCount)
            qCWarning(FS) << "Couldn't read" << candidateCount - p_hashed->size() << "of" << candidateCount
                          << "content files to match them with Modrinth";
        mf_beginFileLookup(*p_hashed, generation);
    });
    QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
    p_worker->start();
}

void ModMetadataEnricher::mf_recordAttempt(const QString& arg_key)
{
    if(m_attemptedFiles.contains(arg_key)) return;
    m_attemptedFiles.insert(arg_key);
    m_attemptedOrder.append(arg_key);
    while(m_attemptedFiles.size() > MAX_ATTEMPTED_FILES && !m_attemptedOrder.isEmpty())
        m_attemptedFiles.remove(m_attemptedOrder.takeFirst());
    if(m_attemptedOrder.size() > MAX_ATTEMPTED_FILES * 2)
    {
        QStringList live;
        for(const QString& key : std::as_const(m_attemptedOrder))
            if(m_attemptedFiles.contains(key)) live.append(key);
        m_attemptedOrder = std::move(live);
    }
}

void ModMetadataEnricher::mf_cancelWorker(bool arg_wait)
{
    if(m_hashCancel)
    {
        m_hashCancel->store(true, std::memory_order_relaxed);
        m_hashCancel.reset();
    }
    m_hashCancel = nullptr;
    if(arg_wait && mp_hashWorker && !mp_hashWorker->wait(WORKER_WAIT_MS))
        qCWarning(FS) << "Mod metadata hash worker did not stop within" << WORKER_WAIT_MS << "ms";
}

void ModMetadataEnricher::mf_beginFileLookup(const QList<Candidate>& arg_candidates, int arg_generation)
{
    if(arg_generation != m_generation) return;
    if(arg_candidates.isEmpty()) { mf_endRun(false); return; }
    m_candidates.clear(); m_hashQueue.clear(); m_versionsByFile.clear();
    m_projects.clear(); m_projectQueue.clear(); m_failures = 0; m_lookups = 0;
    for(const Candidate& candidate : arg_candidates)
    {
        if(!m_candidates.contains(candidate.sha1)) m_hashQueue.append(candidate.sha1);
        m_candidates.insert(candidate.sha1, candidate);
    }
    mf_pumpFileLookup();
}

void ModMetadataEnricher::mf_pumpFileLookup()
{
    if(m_hashQueue.isEmpty())
    {
        QSet<QString> ids;
        for(auto it = m_versionsByFile.constBegin(); it != m_versionsByFile.constEnd(); ++it)
        {
            const QString projectId = it.value().value("project_id").toString();
            if(!projectId.isEmpty()) ids.insert(projectId);
        }
        m_projectQueue = ids.values();
        mf_pumpProjectLookup();
        return;
    }

    //One lookup per unique hash; unknown files answer 404
    const QString hash = m_hashQueue.takeFirst();
    QUrl url(ModrinthApi::url("/version_file/" + hash));
    QUrlQuery query;
    query.addQueryItem("algorithm", "sha1");
    url.setQuery(query);

    ++m_lookups;
    const int generation = m_generation;
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(url.toString(QUrl::FullyEncoded),
                                                                         nullptr, NetworkTicket::ePriority::LOW);
    mp_ticket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this, [this, generation, hash](const QByteArray& arg_data)
    {
        if(generation != m_generation) return;

        const QJsonDocument doc = QJsonDocument::fromJson(arg_data);
        if(doc.isObject())
        {
            const QList<Candidate> matches = m_candidates.values(hash);
            for(const Candidate& candidate : matches)
                m_versionsByFile.insert(candidate.baseFileName, doc.object());
        }
        mf_pumpFileLookup();
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this, generation]()
    {
        if(generation != m_generation) return;

        ++m_failures;
        mf_pumpFileLookup();
    });
}

void ModMetadataEnricher::mf_pumpProjectLookup()
{
    if(m_projectQueue.isEmpty())
    {
        mf_apply();
        return;
    }

    QJsonArray ids;
    while(!m_projectQueue.isEmpty() && ids.size() < PROJECT_BATCH_SIZE)
        ids.append(m_projectQueue.takeFirst());

    QUrl url(ModrinthApi::url("/projects"));
    QUrlQuery query;
    query.addQueryItem("ids", QString::fromUtf8(QJsonDocument(ids).toJson(QJsonDocument::Compact)));
    url.setQuery(query);

    const int generation = m_generation;
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(url.toString(QUrl::FullyEncoded),
                                                                         nullptr, NetworkTicket::ePriority::LOW);
    mp_ticket = p_ticket;

    QObject::connect(p_ticket, &NetworkTicket::done, this, [this, generation](const QByteArray& arg_data)
    {
        if(generation != m_generation) return;

        const QJsonDocument doc = QJsonDocument::fromJson(arg_data);
        if(!doc.isArray())
        {
            qCWarning(NETWORK) << "Modrinth projects were not an array";
            mf_endRun(true);
            return;
        }

        for(const QJsonValue& value : doc.array())
        {
            const QJsonObject project = value.toObject();
            const QString id = project.value("id").toString();
            if(!id.isEmpty()) m_projects.insert(id, project);
        }
        mf_pumpProjectLookup();
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this, generation](const QString& arg_error)
    {
        if(generation != m_generation) return;

        qCWarning(NETWORK) << "Couldn't enrich installed content from Modrinth:" << arg_error;
        mf_endRun(true);
    });
}

int ModMetadataEnricher::applyMatches(QJsonObject* argp_files,
                                      const QHash<QString, QJsonObject>& arg_versionsByFile,
                                      const QHash<QString, QJsonObject>& arg_projects)
{
    if(!argp_files) return 0;

    int enriched = 0;
    for(auto it = arg_versionsByFile.constBegin(); it != arg_versionsByFile.constEnd(); ++it)
    {
        const QJsonObject version = it.value();
        const QString projectId = version.value("project_id").toString();
        if(projectId.isEmpty()) continue;

        QJsonObject entry = argp_files->value(it.key()).toObject();
        if(ModSource::isCurseForge(entry.value("source").toString())) continue;

        entry["source"] = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
        entry["projectId"] = projectId;
        entry["versionId"] = version.value("id").toString();
        entry["version"] = version.value("version_number").toString();

        const QJsonObject project = arg_projects.value(projectId);
        if(!project.isEmpty())
        {
            entry["name"] = project.value("title").toString();
            entry["slug"] = project.value("slug").toString();
            entry["iconUrl"] = project.value("icon_url").toString();
            entry["description"] = project.value("description").toString();
        }

        (*argp_files)[it.key()] = entry;
        ++enriched;
    }
    return enriched;
}

void ModMetadataEnricher::mf_apply()
{
    //Every lookup failing usually means no connection, so allow a retry
    const QString dir = mp_installedModel->contentDirPath();
    if(dir.isEmpty() || (m_lookups > 0 && m_failures == m_lookups))
    {
        mf_endRun(true);
        return;
    }

    const ModSidecar::ReadResult existing = ModSidecar::readChecked(dir, true);
    if(!existing.ok())
    {
        qCWarning(FS) << "Skipping metadata enrichment for" << dir << ":" << existing.error;
        mf_endRun(false);
        return;
    }

    QJsonObject files = existing.files;
    const int enriched = applyMatches(&files, m_versionsByFile, m_projects);
    QString writeError;
    if(enriched > 0 && !ModSidecar::write(dir, files, &writeError))
    {
        qCWarning(FS) << "Couldn't save matched Modrinth metadata to" << dir << ":" << writeError;
        mf_endRun(true);
        return;
    }

    qCInfo(NETWORK) << "Enriched" << enriched << "installed content files from Modrinth";
    mf_endRun(false);

    if(enriched > 0)
    {
        mp_installedModel->refresh();
        emit modsChanged();
    }
}

void ModMetadataEnricher::mf_endRun(bool arg_allowRetry)
{
    if(arg_allowRetry)
    {
        for(const QString& key : std::as_const(m_runAttemptKeys)) m_attemptedFiles.remove(key);
    }

    m_busy = false;
    m_hashQueue.clear();
    m_candidates.clear();
    m_versionsByFile.clear();
    m_projectQueue.clear();
    m_projects.clear();
    m_runAttemptKeys.clear();
    m_failures = 0;
    m_lookups = 0;
}
