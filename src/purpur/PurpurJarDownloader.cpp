//---------------------------------------------------------------------------
// Filename: PurpurJarDownloader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PurpurJarDownloader.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QJsonObject>

#include "src/purpur/PurpurManifestHandler.h"

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
void PurpurJarDownloader::mf_start()
{
    const int build = m_request.flavorInfo.build;
    const QString buildPath = build > 0 ? QString::number(build) : QStringLiteral("latest");

    mf_setStatus("Finding Purpur build");
    mf_fetch(PurpurManifestHandler::projectUrl() + "/" + m_request.version + "/" + buildPath,
             [this](const QByteArray& arg_data) { mf_onBuildFetched(arg_data); });
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void PurpurJarDownloader::mf_onBuildFetched(const QByteArray& arg_build)
{
    const QJsonObject buildObj = QJsonDocument::fromJson(arg_build).object();
    const int build = buildObj.value("build").toString().toInt();
    if(build <= 0)
    {
        mf_fail("Purpur has no server build for " + m_request.version);
        return;
    }

    if(!mf_ensureContentDir()) return;

    m_resolvedFlavorInfo.build = build;
    const QString url = PurpurManifestHandler::projectUrl() + "/" + m_request.version + "/"
                        + QString::number(build) + "/download";

    mf_setStatus("Downloading Purpur " + m_request.version + " build " + QString::number(build));
    mf_downloadFile(url, mf_jarPath(), [this]() { mf_finish(); },
                    buildObj.value("md5").toString().toLatin1(),
                    QCryptographicHash::Md5);
}
