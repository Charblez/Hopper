//---------------------------------------------------------------------------
// Filename: Server.h
// Author: Charles Bassani
// Description: Main server object
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QDateTime>

#include "../flavor/FlavorInfo.h"
#include "../server/VersionInfo.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class Server : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QDateTime creationDateTime READ creationDateTime NOTIFY creationDateTimeChanged)
    Q_PROPERTY(VersionInfo versionInfo READ versionInfo NOTIFY versionInfoChanged)
    Q_PROPERTY(FlavorInfo flavorInfo READ flavorInfo NOTIFY flavorInfoChanged)
    Q_PROPERTY(QString secondary READ secondary NOTIFY secondaryChanged)
    Q_PROPERTY(int javaXms READ javaXms WRITE setJavaXms NOTIFY javaXmsChanged)
    Q_PROPERTY(int javaXmx READ javaXmx WRITE setJavaXmx NOTIFY javaXmxChanged)
    Q_PROPERTY(QString javaBinary READ javaBinary WRITE setJavaBinary NOTIFY javaBinaryChanged)
    Q_PROPERTY(QStringList javaArgs READ javaArgs WRITE setJavaArgs NOTIFY javaArgsChanged)
    Q_PROPERTY(QDir serverDir READ serverDir NOTIFY serverDirChanged)
    Q_PROPERTY(eServerStatus status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool hasIcon READ hasIcon NOTIFY hasIconChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum eServerStatus
    {
        DOWN = 0,
        STARTING,
        RUNNING,
        STOPPING,
        PAUSED,
        CRASHED,
        BROKEN,
        GENERATING,
        PENDING_ACTION,
        NONE
    };
    Q_ENUM(eServerStatus)

    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit Server(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void signEula();
    Q_INVOKABLE void remove();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString name() const;
    QDateTime creationDateTime() const;
    VersionInfo versionInfo() const;
    FlavorInfo flavorInfo() const;
    QString secondary() const;
    int javaXms() const;
    int javaXmx() const;
    QString javaBinary() const;
    QStringList javaArgs() const;
    QDir serverDir() const;
    eServerStatus status() const;
    bool hasIcon() const;

    void setName(const QString& arg_name);
    void setCreationDateTime(const QDateTime& arg_date);
    void setVersionInfo(const VersionInfo& arg_info);
    void setFlavorInfo(const FlavorInfo& arg_info);
    void setSecondary(const QString& arg_secondary);
    void setJavaXms(const int arg_xms);
    void setJavaXmx(const int arg_xmx);
    void setJavaBinary(const QString& arg_javaBinary);
    void setJavaArgs(const QStringList& arg_args);
    void setServerDir(const QDir& arg_dir);
    void setStatus(const eServerStatus arg_status);
    void setHasIcon(const bool arg_has);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_name;
    QDateTime m_creationDateTime;
    VersionInfo m_versionInfo;
    FlavorInfo m_flavorInfo;
    QString m_secondary;
    int m_javaXms;
    int m_javaXmx;
    QString m_javaBinary;
    QStringList m_javaArgs;
    QDir m_serverDir;
    eServerStatus m_status = NONE;
    bool m_hasIcon = false;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void nameChanged();
    void creationDateTimeChanged();
    void versionInfoChanged();
    void flavorInfoChanged();
    void secondaryChanged();
    void javaXmsChanged();
    void javaXmxChanged();
    void javaBinaryChanged();
    void javaArgsChanged();
    void serverDirChanged();
    void statusChanged();
    void hasIconChanged();
    void iconChanged();
};
