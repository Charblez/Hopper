//---------------------------------------------------------------------------
// Filename: FlavorJarDownloader_Base.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FlavorJarDownloader_Base.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QFileInfo>
#include <QTimer>

#include "src/core/Logging.h"
#include "src/flavor/ChecksumUtils.h"
#include "src/network/HashingFile.h"
#include "src/network/NetworkAccessManager.h"
#include "src/network/NetworkTicket.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define PROCESS_OUTPUT_LIMIT 12000
#define PROCESS_OUTPUT_TAIL 1600

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
FlavorJarDownloader_Base::FlavorJarDownloader_Base(QObject* argp_parent)
    : QObject(argp_parent) {}

FlavorJarDownloader_Base::~FlavorJarDownloader_Base()
{
    mf_stopActiveWork();
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void FlavorJarDownloader_Base::download(const FlavorInstallRequest& arg_request)
{
    if(m_downloading)
    {
        qCWarning(SERVER) << "Downloader already in use";
        return;
    }

    m_downloading = true;
    ++m_generation;
    m_request = arg_request;
    m_resolvedFlavorInfo = arg_request.flavorInfo;
    m_processOutput.clear();

    if(!m_request.serverDir.exists())
    {
        mf_fail("Server folder doesn't exist: " + m_request.serverDir.absolutePath());
        return;
    }

    mf_start();
}

void FlavorJarDownloader_Base::cancel()
{
    const bool wasDownloading = m_downloading;
    ++m_generation;
    m_downloading = false;
    mf_stopActiveWork();
    if(wasDownloading) emit jarDownloadCancelled();
}

FlavorInfo FlavorJarDownloader_Base::resolvedFlavorInfo() const
{
    return m_resolvedFlavorInfo;
}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
void FlavorJarDownloader_Base::mf_fetch(const QString& arg_url,
                                        const DataCallback& arg_onDone,
                                        const FailCallback& arg_onFail)
{
    const quint64 generation = m_generation;
    mp_ticket = NetworkAccessManager::instance().fetchData(arg_url);
    NetworkTicket* p_ticket = mp_ticket;
    mf_startDownloadTimer(generation, QStringLiteral("metadata request"));

    QObject::connect(p_ticket, &NetworkTicket::done, this,
                     [this, generation, arg_onDone](const QByteArray& arg_data)
    {
        if(!mf_isCurrent(generation)) return;
        mf_stopDownloadTimer();
        arg_onDone(arg_data);
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this,
                     [this, generation, p_ticket, arg_onFail](const QString& arg_reason)
    {
        if(!mf_isCurrent(generation)) return;
        mf_stopDownloadTimer();
        const int status = p_ticket ? p_ticket->httpStatus() : 0;
        if(arg_onFail) arg_onFail(arg_reason, status);
        else mf_fail(arg_reason);
    });
}

void FlavorJarDownloader_Base::mf_downloadFile(const QString& arg_url,
                                               const QString& arg_destination,
                                               const DoneCallback& arg_onDone,
                                               const QByteArray& arg_expectedHex,
                                               QCryptographicHash::Algorithm arg_algorithm,
                                               eHashPolicy arg_hashPolicy)
{
    const QString fileName = QFileInfo(arg_destination).fileName();
    const QByteArray expectedHex = arg_expectedHex.trimmed();

    if(expectedHex.isEmpty())
    {
        if(arg_hashPolicy == eHashPolicy::Required)
        {
            mf_fail("Missing expected checksum for " + fileName);
            return;
        }
        qCWarning(SERVER) << "Downloading" << fileName
                          << "without checksum verification (upstream publishes no checksum)";
    }
    else if(!ChecksumUtils::isValidHexDigest(expectedHex, arg_algorithm))
    {
        mf_fail("Invalid expected checksum for " + fileName);
        return;
    }

    const quint64 generation = m_generation;
    const QString partialPath = arg_destination + ".part";
    m_activePartialPath = partialPath;

    HashingFile* p_file = new HashingFile(partialPath, arg_algorithm);
    mp_ticket = NetworkAccessManager::instance().fetchData(arg_url, p_file);
    mp_ticket->setMaxResponseBytes(MAX_DOWNLOAD_BYTES);
    p_file->setParent(mp_ticket);
    mf_startDownloadTimer(generation, fileName);

    QObject::connect(mp_ticket, &NetworkTicket::progress,
                     this, &FlavorJarDownloader_Base::progress);

    QObject::connect(mp_ticket, &NetworkTicket::written, this,
                     [this, generation, p_file, partialPath, arg_destination,
                      fileName, expectedHex, arg_onDone]()
    {
        if(!mf_isCurrent(generation)) return;
        mf_stopDownloadTimer();
        m_activePartialPath.clear();

        //Hashes are compared case-insensitively since APIs differ
        if(!expectedHex.isEmpty()
           && p_file->hexDigest().compare(expectedHex, Qt::CaseInsensitive) != 0)
        {
            QFile::remove(partialPath);
            mf_fail("Downloaded file failed its integrity check: " + fileName);
            return;
        }

        QFile::remove(arg_destination);
        if(!QFile::rename(partialPath, arg_destination))
        {
            QFile::remove(partialPath);
            mf_fail("Couldn't move download into place: " + fileName);
            return;
        }

        arg_onDone();
    });

    QObject::connect(mp_ticket, &NetworkTicket::failed, this,
                     [this, generation, partialPath](const QString& arg_reason)
    {
        QFile::remove(partialPath);
        if(!mf_isCurrent(generation)) return;
        mf_stopDownloadTimer();
        m_activePartialPath.clear();
        mf_fail(arg_reason);
    });
}

void FlavorJarDownloader_Base::mf_downloadServerJar(const QString& arg_url,
                                                    const QByteArray& arg_expectedHex,
                                                    QCryptographicHash::Algorithm arg_algorithm,
                                                    eHashPolicy arg_hashPolicy)
{
    mf_downloadFile(arg_url, mf_jarPath(), [this]() { mf_finish(); },
                    arg_expectedHex, arg_algorithm, arg_hashPolicy);
}

void FlavorJarDownloader_Base::mf_runJava(const QStringList& arg_arguments,
                                          const QString& arg_workingDir,
                                          const ProcessCallback& arg_onFinished,
                                          int arg_timeoutMs)
{
    const quint64 generation = m_generation;
    const int timeoutMs = arg_timeoutMs > 0 ? arg_timeoutMs : m_processTimeoutMs;
    m_processOutput.clear();

    mp_process = new QProcess(this);
    mp_process->setProgram(mf_javaProgram());
    mp_process->setArguments(arg_arguments);
    mp_process->setWorkingDirectory(arg_workingDir);
    mp_process->setProcessChannelMode(QProcess::MergedChannels);
    mp_process->setStandardInputFile(QProcess::nullDevice());

    QProcess* p_process = mp_process;
    mf_stopProcessTimer();
    mp_processTimer = new QTimer(this);
    mp_processTimer->setSingleShot(true);
    QObject::connect(mp_processTimer, &QTimer::timeout, this, [this, generation, timeoutMs]()
    {
        if(!mf_isCurrent(generation)) return;
        const QString duration = timeoutMs >= 1000
                                     ? QString::number(timeoutMs / 1000) + QStringLiteral("s")
                                     : QString::number(timeoutMs) + QStringLiteral("ms");
        mf_fail("Installer process timed out after " + duration + mf_processOutputTail());
    });
    mp_processTimer->start(timeoutMs);

    QObject::connect(p_process, &QProcess::readyReadStandardOutput, this, [this, p_process]()
    {
        m_processOutput += QString::fromLocal8Bit(p_process->readAllStandardOutput());
        if(m_processOutput.size() > PROCESS_OUTPUT_LIMIT)
            m_processOutput = m_processOutput.right(PROCESS_OUTPUT_LIMIT);

        //Surface the latest line so long installs don't look frozen
        const QStringList lines = m_processOutput.split('\n', Qt::SkipEmptyParts);
        if(!lines.isEmpty())
        {
            const QString line = lines.last().simplified();
            if(!line.isEmpty()) mf_setStatus(line.left(160));
        }
    });

    QObject::connect(p_process, &QProcess::finished, this,
                     [this, generation, p_process, arg_onFinished](int arg_exitCode, QProcess::ExitStatus arg_status)
    {
        p_process->deleteLater();
        if(!mf_isCurrent(generation)) return;
        mf_stopProcessTimer();
        if(mp_process == p_process) mp_process = nullptr;
        arg_onFinished(arg_status == QProcess::NormalExit ? arg_exitCode : -1);
    });

    QObject::connect(p_process, &QProcess::errorOccurred, this,
                     [this, generation, p_process](QProcess::ProcessError arg_error)
    {
        //Crashes still deliver finished(); only launch failures end here
        if(arg_error != QProcess::FailedToStart) return;
        p_process->deleteLater();
        if(!mf_isCurrent(generation)) return;
        mf_stopProcessTimer();
        if(mp_process == p_process) mp_process = nullptr;
        mf_fail("Couldn't start Java (" + mf_javaProgram() + "): " + p_process->errorString());
    });

    qCDebug(SERVER) << "Running" << mf_javaProgram() << arg_arguments << "in" << arg_workingDir;
    p_process->start();
}

void FlavorJarDownloader_Base::mf_setDownloadTimeoutMs(int arg_timeoutMs)
{
    if(arg_timeoutMs > 0) m_downloadTimeoutMs = arg_timeoutMs;
}

void FlavorJarDownloader_Base::mf_setProcessTimeoutMs(int arg_timeoutMs)
{
    if(arg_timeoutMs > 0) m_processTimeoutMs = arg_timeoutMs;
}

void FlavorJarDownloader_Base::mf_setStatus(const QString& arg_status) { emit statusChanged(arg_status); }

void FlavorJarDownloader_Base::mf_finish()
{
    mf_stopDownloadTimer();
    mf_stopProcessTimer();
    m_downloading = false;
    emit jarDownloaded();
}

void FlavorJarDownloader_Base::mf_fail(const QString& arg_reason)
{
    if(!m_downloading) return;
    m_downloading = false;
    ++m_generation;
    mf_stopActiveWork();
    qCWarning(SERVER) << "Jar download failed:" << arg_reason;
    emit jarDownloadFailed(arg_reason);
}

QString FlavorJarDownloader_Base::mf_jarPath() const { return m_request.serverDir.filePath("server.jar"); }

QString FlavorJarDownloader_Base::mf_javaProgram() const
{
    return m_request.javaBinary.trimmed().isEmpty() ? QStringLiteral("java")
                                                    : m_request.javaBinary.trimmed();
}

QString FlavorJarDownloader_Base::mf_processOutputTail() const
{
    const QString tail = m_processOutput.trimmed().right(PROCESS_OUTPUT_TAIL).trimmed();
    return tail.isEmpty() ? QString() : "\n\n" + tail;
}

bool FlavorJarDownloader_Base::mf_ensureContentDir()
{
    const QString dirName = m_request.flavorInfo.contentDirName();
    if(dirName.isEmpty() || m_request.serverDir.mkpath(dirName)) return true;

    mf_fail("Couldn't create " + dirName + " folder");
    return false;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void FlavorJarDownloader_Base::mf_startDownloadTimer(quint64 arg_generation, const QString& arg_label)
{
    mf_stopDownloadTimer();
    mp_downloadTimer = new QTimer(this);
    mp_downloadTimer->setSingleShot(true);
    const int timeoutMs = m_downloadTimeoutMs;
    QObject::connect(mp_downloadTimer, &QTimer::timeout, this, [this, arg_generation, arg_label, timeoutMs]()
    {
        if(!mf_isCurrent(arg_generation)) return;
        const QString duration = timeoutMs >= 1000
                                     ? QString::number(timeoutMs / 1000) + QStringLiteral("s")
                                     : QString::number(timeoutMs) + QStringLiteral("ms");
        mf_fail("Download timed out after " + duration + ": " + arg_label);
    });
    mp_downloadTimer->start(timeoutMs);
}

void FlavorJarDownloader_Base::mf_stopDownloadTimer()
{
    if(!mp_downloadTimer) return;
    mp_downloadTimer->stop();
    mp_downloadTimer->deleteLater();
    mp_downloadTimer = nullptr;
}

void FlavorJarDownloader_Base::mf_stopProcessTimer()
{
    if(!mp_processTimer) return;
    mp_processTimer->stop();
    mp_processTimer->deleteLater();
    mp_processTimer = nullptr;
}

void FlavorJarDownloader_Base::mf_stopActiveWork()
{
    mf_stopDownloadTimer();
    mf_stopProcessTimer();

    if(mp_ticket)
    {
        mp_ticket->disconnect(this);
        mp_ticket->cancel();
        mp_ticket = nullptr;
    }

    if(!m_activePartialPath.isEmpty())
    {
        QFile::remove(m_activePartialPath);
        m_activePartialPath.clear();
    }

    if(mp_process)
    {
        mp_process->disconnect(this);
        if(mp_process->state() != QProcess::NotRunning)
        {
            mp_process->kill();
            mp_process->waitForFinished(1000);
        }
        mp_process->deleteLater();
        mp_process = nullptr;
    }
}

bool FlavorJarDownloader_Base::mf_isCurrent(quint64 arg_generation) const
{
    return m_downloading && arg_generation == m_generation;
}
