//---------------------------------------------------------------------------
// Filename: PaperJarDownloader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PaperJarDownloader.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QJsonObject>

#include "src/paper/PaperManifestHandler.h"

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
void PaperJarDownloader::mf_start()
{
    const int build = m_request.flavorInfo.build;
    const QString buildPath = build > 0 ? QString::number(build) : QStringLiteral("latest");

    mf_setStatus("Finding Paper build");
    mf_fetch(PaperManifestHandler::projectUrl() + "/versions/" + m_request.version + "/builds/" + buildPath,
             [this](const QByteArray& arg_data) { mf_onBuildFetched(arg_data); });
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void PaperJarDownloader::mf_onBuildFetched(const QByteArray& arg_build)
{
    const QJsonObject buildObj = QJsonDocument::fromJson(arg_build).object();
    const QJsonObject serverObj = buildObj.value("downloads").toObject()
                                  .value("server:default").toObject();

    const int build = buildObj.value("id").toInt();
    const QString url = serverObj.value("url").toString();
    if(build <= 0 || url.isEmpty())
    {
        mf_fail("Paper has no server build for " + m_request.version);
        return;
    }

    if(!mf_ensureContentDir()) return;

    m_resolvedFlavorInfo.build = build;
    mf_setStatus("Downloading Paper " + m_request.version + " build " + QString::number(build));
    mf_downloadFile(url, mf_jarPath(), [this]() { mf_finish(); },
                    serverObj.value("checksums").toObject().value("sha256").toString().toLatin1(),
                    QCryptographicHash::Sha256);
}
