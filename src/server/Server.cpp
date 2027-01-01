//---------------------------------------------------------------------------
// Filename: Server.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "Server.h"
//---------------------------------------------------------------------------

#include <QImage>
#include <QImageReader>
#include <QUrlQuery>
#include <algorithm>
#include <array>
#include <cmath>

#include "src/players/PlayerActivity.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
Server::Server(QObject *argp_parent)
    : QObject(argp_parent)
{
    //Ensure each server has a uuid
    m_id = QUuid::createUuid();
    mp_playerActivity = new PlayerActivity(*this);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString Server::id() const { return m_id.toString(); }
QString Server::name() const { return m_name; }
QDateTime Server::createdAt() const { return m_createdAt; }
VersionInfo Server::versionInfo() const { return m_versionInfo; }
FlavorInfo Server::flavorInfo() const { return m_flavorInfo; }
int Server::javaXms() const { return m_javaXms; }
int Server::javaXmx() const { return m_javaXmx; }
QString Server::javaBinary() const { return m_javaBinary; }
QStringList Server::javaArgs() const { return m_javaArgs; }
QDir Server::serverDir() const { return m_serverDir; }
Server::eServerStatus Server::status() const { return m_status; }
bool Server::hasIcon() const { return m_hasIcon; }
QUrl Server::iconPath() const
{
    if(!m_hasIcon) return {};
    QUrl url = QUrl::fromLocalFile(m_serverDir.filePath("icon.png"));
    QUrlQuery query;
    query.addQueryItem("revision", QString::number(m_iconRevision));
    url.setQuery(query);
    return url;
}

QColor Server::iconPrimaryColor() const
{
    if(m_iconColorsDirty) mf_extractIconColors();
    return m_iconPrimaryColor;
}

QColor Server::iconSecondaryColor() const
{
    if(m_iconColorsDirty) mf_extractIconColors();
    return m_iconSecondaryColor;
}

bool Server::favorited() const { return m_favorited; }
bool Server::portForwarded() const { return m_portForwarded; }
QString Server::statusMessage() const { return m_statusMessage; }
QStringList Server::onlinePlayers() const { return m_onlinePlayers; }
int Server::onlinePlayerCount() const { return m_onlinePlayers.size(); }
bool Server::modpackInstalling() const { return m_modpackInstalling; }
PlayerActivity* Server::playerActivity() const { return mp_playerActivity; }

void Server::setName(const QString &arg_name)
{
    if(arg_name != m_name)
    {
        m_name = arg_name;
        emit nameChanged();
    }
}

void Server::setCreatedAt(const QDateTime& arg_at)
{
    if(arg_at != m_createdAt)
    {
        m_createdAt = arg_at;
        emit createdAtChanged();
    }
}

void Server::setVersionInfo(const VersionInfo &arg_info)
{
    if(arg_info != m_versionInfo)
    {
        m_versionInfo = arg_info;
        emit versionInfoChanged();
    }
}

void Server::setFlavorInfo(const FlavorInfo &arg_info)
{
    if(arg_info != m_flavorInfo)
    {
        m_flavorInfo = arg_info;
        emit flavorInfoChanged();
    }
}

void Server::setJavaXms(const int arg_xms)
{
    if(arg_xms != m_javaXms)
    {
        m_javaXms = arg_xms;
        emit javaXmsChanged();
    }
}

void Server::setJavaXmx(const int arg_xmx)
{
    if(arg_xmx != m_javaXmx)
    {
        m_javaXmx = arg_xmx;
        emit javaXmxChanged();
    }
}

void Server::setJavaBinary(const QString &arg_javaBinary)
{
    if(arg_javaBinary != m_javaBinary)
    {
        m_javaBinary = arg_javaBinary;
        emit javaBinaryChanged();
    }
}

void Server::setJavaArgs(const QStringList &arg_args)
{
    if(arg_args != m_javaArgs)
    {
        m_javaArgs = arg_args;
        emit javaArgsChanged();
    }
}

void Server::setServerDir(const QDir &arg_dir)
{
    if(arg_dir != m_serverDir)
    {
        m_serverDir = arg_dir;
        m_iconColorsDirty = true;
        emit serverDirChanged();
    }
}

void Server::setStatus(const eServerStatus arg_status)
{
    if(arg_status != m_status)
    {
        m_status = arg_status;
        emit statusChanged();
        if(m_status != RUNNING && m_status != STOPPING) setOnlinePlayers({});
    }
}

void Server::setHasIcon(const bool arg_has)
{
    if(arg_has != m_hasIcon)
    {
        m_hasIcon = arg_has;
        m_iconColorsDirty = true;
        emit hasIconChanged();
        emit iconChanged();
    }
}

void Server::refreshIcon()
{
    ++m_iconRevision;
    m_iconColorsDirty = true;
    emit iconChanged();
}

void Server::setFavorited(const bool arg_favorited)
{
    if(arg_favorited != m_favorited)
    {
        m_favorited = arg_favorited;
        emit favoritedChanged();
    }
}

void Server::setPortForwarded(const bool arg_forwarded)
{
    if(arg_forwarded != m_portForwarded)
    {
        m_portForwarded = arg_forwarded;
        emit portForwardedChanged();
    }
}

void Server::setStatusMessage(const QString& arg_message)
{
    if(arg_message != m_statusMessage)
    {
        m_statusMessage = arg_message;
        emit statusMessageChanged();
    }
}

void Server::setOnlinePlayers(const QStringList& arg_players)
{
    if(arg_players != m_onlinePlayers)
    {
        m_onlinePlayers = arg_players;
        emit onlinePlayersChanged();
    }
}

void Server::setModpackInstalling(const bool arg_installing)
{
    if(arg_installing != m_modpackInstalling)
    {
        m_modpackInstalling = arg_installing;
        emit modpackInstallingChanged();
    }
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void Server::mf_extractIconColors() const
{
    m_iconColorsDirty = false;
    m_iconPrimaryColor = QColor();
    m_iconSecondaryColor = QColor();

    if(!m_hasIcon) return;

    QImageReader reader(m_serverDir.filePath("icon.png"));
    reader.setScaledSize(QSize(32, 32));
    QImage image = reader.read();
    if(image.isNull()) return;

    if(image.format() != QImage::Format_ARGB32)
        image = image.convertToFormat(QImage::Format_ARGB32);

    struct Bucket
    {
        double weight = 0.0;
        double r = 0.0;
        double g = 0.0;
        double b = 0.0;
        int hueBin = -1;
    };

    //12 hue buckets + 1 neutral bucket for grayscale icons
    std::array<Bucket, 13> buckets{};
    for(int i = 0; i < 12; ++i) buckets[i].hueBin = i;

    for(int y = 0; y < image.height(); ++y)
    {
        const QRgb* line = reinterpret_cast<const QRgb*>(image.constScanLine(y));
        for(int x = 0; x < image.width(); ++x)
        {
            const QColor c = QColor::fromRgba(line[x]);
            if(c.alpha() < 128) continue;

            float h = 0.0f, s = 0.0f, l = 0.0f;
            c.getHslF(&h, &s, &l);

            const bool chromatic = (h >= 0.0f && s >= 0.16f && l >= 0.10f && l <= 0.92f);
            const int idx = chromatic ? (static_cast<int>(std::floor(h * 12.0f)) % 12) : 12;

            //Favor vivid, mid-tone colors over near-black/near-white backgrounds
            const double lightnessFactor = 1.0 - std::abs(static_cast<double>(l) - 0.5) * 0.9;
            const double weight = chromatic ? (0.35 + static_cast<double>(s) * 1.8) * std::max(0.2, lightnessFactor)
                                            : 0.18 * std::max(0.2, lightnessFactor);

            buckets[idx].weight += weight;
            buckets[idx].r += c.redF() * weight;
            buckets[idx].g += c.greenF() * weight;
            buckets[idx].b += c.blueF() * weight;
        }
    }

    auto bucketColor = [](const Bucket& b) -> QColor {
        if(b.weight <= 0.0) return {};
        return QColor::fromRgbF(
            std::clamp(static_cast<float>(b.r / b.weight), 0.0f, 1.0f),
            std::clamp(static_cast<float>(b.g / b.weight), 0.0f, 1.0f),
            std::clamp(static_cast<float>(b.b / b.weight), 0.0f, 1.0f)
        );
    };

    std::array<int, 13> order = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        return buckets[a].weight > buckets[b].weight;
    });

    //Prefer chromatic primary if available with meaningful presence
    int primaryIdx = order[0];
    if(primaryIdx == 12)
    {
        for(int idx : order)
        {
            if(idx != 12 && buckets[idx].weight > buckets[12].weight * 0.25)
            {
                primaryIdx = idx;
                break;
            }
        }
    }

    if(buckets[primaryIdx].weight <= 0.0) return;
    m_iconPrimaryColor = bucketColor(buckets[primaryIdx]);

    //Find a distinct secondary color (at least 2 hue bins away)
    int secondaryIdx = -1;
    for(int idx : order)
    {
        if(idx == primaryIdx || buckets[idx].weight <= 0.0) continue;
        if(idx != 12 && primaryIdx != 12)
        {
            int dist = std::abs(idx - primaryIdx);
            dist = std::min(dist, 12 - dist);
            if(dist < 2) continue;
        }
        if(buckets[idx].weight >= buckets[primaryIdx].weight * 0.08)
        {
            secondaryIdx = idx;
            break;
        }
    }

    if(secondaryIdx >= 0)
    {
        m_iconSecondaryColor = bucketColor(buckets[secondaryIdx]);
    }
    else
    {
        float h = 0.0f, s = 0.0f, l = 0.0f;
        m_iconPrimaryColor.getHslF(&h, &s, &l);
        const float nextHue = h >= 0.0f ? std::fmod(h + 0.09f, 1.0f) : 0.0f;
        m_iconSecondaryColor = QColor::fromHslF(nextHue, std::min(1.0f, s * 0.9f), std::clamp(l + 0.10f, 0.25f, 0.75f));
    }
}
