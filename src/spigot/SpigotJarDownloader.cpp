//---------------------------------------------------------------------------
// Filename: SpigotJarDownloader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "SpigotJarDownloader.h"
//---------------------------------------------------------------------------

#include <QFileInfo>
#include <QStandardPaths>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define BUILDTOOLS_URL "https://hub.spigotmc.org/jenkins/job/BuildTools/lastSuccessfulBuild/artifact/target/BuildTools.jar"
#define BUILDTOOLS_TIMEOUT_MS (15 * 60 * 1000)

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
void SpigotJarDownloader::mf_start()
{
    if(QStandardPaths::findExecutable("git").isEmpty())
    {
        mf_fail("Spigot is built with BuildTools, which needs Git. Install Git and make sure it's on your PATH.");
        return;
    }

    if(!QDir().mkpath(mf_workDir()))
    {
        mf_fail("Couldn't create BuildTools folder");
        return;
    }

    const QString buildToolsPath = QDir(mf_workDir()).filePath("BuildTools.jar");
    mf_setStatus("Downloading BuildTools");
    //Spigot's Jenkins lastSuccessfulBuild endpoint rebuilds continuously and
    //publishes no static .sha256/.sha1 sidecar checksum; transport relies on HTTPS.
    mf_downloadFile(BUILDTOOLS_URL, buildToolsPath, [this, buildToolsPath]()
    {
        mf_runBuildTools(buildToolsPath);
    }, {}, QCryptographicHash::Sha256, eHashPolicy::AllowUnverified);
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void SpigotJarDownloader::mf_runBuildTools(const QString& arg_buildToolsPath)
{
    mf_setStatus("Building Spigot " + m_request.version + ". First builds can take several minutes.");
    emit progress(1, 2);

    mf_runJava({"-jar", arg_buildToolsPath,
                "--rev", m_request.version,
                "--output-dir", m_request.serverDir.absolutePath(),
                "--final-name", "server.jar"},
               mf_workDir(),
               [this](int arg_exitCode)
    {
        const QString output = mf_processOutputTail();

        //BuildTools clones several repositories; none are needed afterwards
        if(!QDir(mf_workDir()).removeRecursively())
            qCWarning(SERVER) << "Couldn't remove BuildTools folder" << mf_workDir();

        if(arg_exitCode != 0)
        {
            mf_fail("BuildTools exited with code " + QString::number(arg_exitCode) + output);
            return;
        }

        if(QFileInfo(mf_jarPath()).size() <= 0)
        {
            mf_fail("BuildTools didn't produce a server jar" + output);
            return;
        }

        if(!mf_ensureContentDir()) return;

        qCDebug(SERVER) << "Spigot" << m_request.version << "built in" << m_request.serverDir.absolutePath();
        emit progress(2, 2);
        mf_finish();
    }, BUILDTOOLS_TIMEOUT_MS);
}

QString SpigotJarDownloader::mf_workDir() const
{
    return m_request.serverDir.filePath(".hopper/buildtools");
}
