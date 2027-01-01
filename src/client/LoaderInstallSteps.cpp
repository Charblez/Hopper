//---------------------------------------------------------------------------
// Filename: LoaderInstallSteps.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "LoaderInstallSteps.h"
//---------------------------------------------------------------------------

#include <QFileInfo>

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
LoaderInstallSteps::LoaderInstallSteps(QObject* argp_parent)
    : FlavorJarDownloader_Base(argp_parent)
{
    const auto endRun = [this]() { ++m_run; };
    QObject::connect(this, &FlavorJarDownloader_Base::jarDownloaded, this, endRun);
    QObject::connect(this, &FlavorJarDownloader_Base::jarDownloadCancelled, this, endRun);
    QObject::connect(this, &FlavorJarDownloader_Base::jarDownloadFailed, this, [this](const QString& arg_reason)
    {
        ++m_run;
        emit failed(m_hint.isEmpty() ? arg_reason : arg_reason + ". " + m_hint);
    });
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void LoaderInstallSteps::start(const QString& arg_javaPath, const DoneCallback& arg_begin)
{
    m_begin = arg_begin;

    //The base insists on an existing folder, but every step here names its own
    FlavorInstallRequest request;
    request.serverDir = QDir::root();
    request.javaBinary = arg_javaPath;
    download(request);
}

void LoaderInstallSteps::finish() { mf_finish(); }

void LoaderInstallSteps::fail(const QString& arg_reason)
{
    m_hint.clear();
    mf_fail(arg_reason);
}

void LoaderInstallSteps::later(const DoneCallback& arg_step)
{
    QMetaObject::invokeMethod(this, [this, arg_step, run = m_run]()
    {
        if(run == m_run) arg_step();
    }, Qt::QueuedConnection);
}

void LoaderInstallSteps::fetch(const QString& arg_url, const DataCallback& arg_onDone)
{
    m_hint = tr("Check your connection and disk space, then try again.");
    mf_fetch(arg_url, arg_onDone);
}

void LoaderInstallSteps::downloadFile(const QString& arg_url, const QString& arg_destination,
                                      const QByteArray& arg_sha1, const DoneCallback& arg_onDone)
{
    const QString folder = QFileInfo(arg_destination).absolutePath();
    if(!QDir().mkpath(folder))
    {
        fail(tr("Couldn't create the folder %1. Check that Hopper may write there.").arg(folder));
        return;
    }

    m_hint = tr("Check your connection and disk space, then try again.");
    mf_downloadFile(arg_url, arg_destination, arg_onDone, arg_sha1, QCryptographicHash::Sha1);
}

void LoaderInstallSteps::runJava(const QStringList& arg_arguments, const QString& arg_workingDir,
                                 const ProcessCallback& arg_onFinished)
{
    m_hint = tr("Choose another Java and try again.");
    mf_runJava(arg_arguments, arg_workingDir, arg_onFinished);
}

QString LoaderInstallSteps::javaOutputTail() const { return mf_processOutputTail(); }

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
void LoaderInstallSteps::mf_start() { m_begin(); }
