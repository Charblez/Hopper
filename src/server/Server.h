//---------------------------------------------------------------------------
// Filename: Server.h
// Author: Charles Bassani
// Description: Main server object
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QColor>
#include <QDir>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QDateTime>
#include <QUrl>
#include <QUuid>

#include "../flavor/FlavorInfo.h"
#include "../version/VersionInfo.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class PlayerActivity;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class Server : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString name READ name NOTIFY nameChanged)
    Q_PROPERTY(QDateTime createdAt READ createdAt NOTIFY createdAtChanged)
    Q_PROPERTY(VersionInfo versionInfo READ versionInfo NOTIFY versionInfoChanged)
    Q_PROPERTY(FlavorInfo flavorInfo READ flavorInfo NOTIFY flavorInfoChanged)
    Q_PROPERTY(int javaXms READ javaXms WRITE setJavaXms NOTIFY javaXmsChanged)
    Q_PROPERTY(int javaXmx READ javaXmx WRITE setJavaXmx NOTIFY javaXmxChanged)
    Q_PROPERTY(QString javaBinary READ javaBinary WRITE setJavaBinary NOTIFY javaBinaryChanged)
    Q_PROPERTY(QStringList javaArgs READ javaArgs WRITE setJavaArgs NOTIFY javaArgsChanged)
    Q_PROPERTY(QDir serverDir READ serverDir NOTIFY serverDirChanged)
    Q_PROPERTY(eServerStatus status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool hasIcon READ hasIcon NOTIFY hasIconChanged)
    Q_PROPERTY(QUrl iconPath READ iconPath NOTIFY iconChanged)
    Q_PROPERTY(QColor iconPrimaryColor READ iconPrimaryColor NOTIFY iconChanged)
    Q_PROPERTY(QColor iconSecondaryColor READ iconSecondaryColor NOTIFY iconChanged)
    Q_PROPERTY(bool favorited READ favorited WRITE setFavorited NOTIFY favoritedChanged)
    Q_PROPERTY(bool portForwarded READ portForwarded WRITE setPortForwarded NOTIFY portForwardedChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QStringList onlinePlayers READ onlinePlayers NOTIFY onlinePlayersChanged)
    Q_PROPERTY(int onlinePlayerCount READ onlinePlayerCount NOTIFY onlinePlayersChanged)
    Q_PROPERTY(bool modpackInstalling READ modpackInstalling NOTIFY modpackInstallingChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum eServerStatus
    {
        STOPPED = 0,
        STARTING,
        RUNNING,
        STOPPING,
        CRASHED,
        BROKEN,
        GENERATING,
        PENDING_EULA,
        NONE
    };
    Q_ENUM(eServerStatus)

    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit Server(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString id() const;
    QString name() const;
    QDateTime createdAt() const;
    VersionInfo versionInfo() const;
    FlavorInfo flavorInfo() const;
    int javaXms() const;
    int javaXmx() const;
    QString javaBinary() const;
    QStringList javaArgs() const;
    QDir serverDir() const;
    eServerStatus status() const;
    bool hasIcon() const;
    QUrl iconPath() const;
    QColor iconPrimaryColor() const;
    QColor iconSecondaryColor() const;
    bool favorited() const;
    bool portForwarded() const;
    QString statusMessage() const;
    QStringList onlinePlayers() const;
    int onlinePlayerCount() const;
    bool modpackInstalling() const;
    PlayerActivity* playerActivity() const;

    void setName(const QString& arg_name);
    void setCreatedAt(const QDateTime& arg_at);
    void setVersionInfo(const VersionInfo& arg_info);
    void setFlavorInfo(const FlavorInfo& arg_info);
    void setJavaXms(const int arg_xms);
    void setJavaXmx(const int arg_xmx);
    void setJavaBinary(const QString& arg_javaBinary);
    void setJavaArgs(const QStringList& arg_args);
    void setServerDir(const QDir& arg_dir);
    void setStatus(const eServerStatus arg_status);
    void setHasIcon(const bool arg_has);
    void refreshIcon();
    void setFavorited(const bool arg_favorited);
    void setPortForwarded(const bool arg_forwarded);

    //Detail for the current status, such as installer progress
    void setStatusMessage(const QString& arg_message);
    void setOnlinePlayers(const QStringList& arg_players);
    void setModpackInstalling(const bool arg_installing);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_extractIconColors() const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QUuid m_id;
    QString m_name;
    QDateTime m_createdAt;
    VersionInfo m_versionInfo;
    FlavorInfo m_flavorInfo;
    int m_javaXms = 0;
    int m_javaXmx = 0;
    QString m_javaBinary;
    QStringList m_javaArgs;
    QDir m_serverDir;
    eServerStatus m_status = NONE;
    bool m_hasIcon = false;
    quint64 m_iconRevision = 0;
    mutable bool m_iconColorsDirty = true;
    mutable QColor m_iconPrimaryColor;
    mutable QColor m_iconSecondaryColor;
    bool m_favorited = false;
    bool m_portForwarded = false;
    QString m_statusMessage;
    QStringList m_onlinePlayers;
    bool m_modpackInstalling = false;
    PlayerActivity* mp_playerActivity = nullptr;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void nameChanged();
    void createdAtChanged();
    void versionInfoChanged();
    void flavorInfoChanged();
    void javaXmsChanged();
    void javaXmxChanged();
    void javaBinaryChanged();
    void javaArgsChanged();
    void serverDirChanged();
    void statusChanged();
    void hasIconChanged();
    void iconChanged();
    void favoritedChanged();
    void portForwardedChanged();
    void statusMessageChanged();
    void onlinePlayersChanged();
    void modpackInstallingChanged();
};
