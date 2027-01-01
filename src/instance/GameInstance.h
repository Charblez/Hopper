//---------------------------------------------------------------------------
// Filename: GameInstance.h
// Author: Charles Bassani
// Description: What servers and clients have in common: a folder running one
//              Minecraft version and flavor, with its name, icon and Java
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QColor>
#include <QDateTime>
#include <QDir>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QUuid>

#include "../flavor/FlavorInfo.h"
#include "../version/VersionInfo.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class GameInstance : public QObject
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
    Q_PROPERTY(QDir dir READ dir NOTIFY dirChanged)
    Q_PROPERTY(bool hasIcon READ hasIcon NOTIFY hasIconChanged)
    Q_PROPERTY(QUrl iconPath READ iconPath NOTIFY iconChanged)
    Q_PROPERTY(QColor iconPrimaryColor READ iconPrimaryColor NOTIFY iconChanged)
    Q_PROPERTY(QColor iconSecondaryColor READ iconSecondaryColor NOTIFY iconChanged)
    Q_PROPERTY(bool favorited READ favorited WRITE setFavorited NOTIFY favoritedChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(bool isClient READ isClient CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY statusChanged)

public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    virtual bool isClient() const = 0;

    //Starting, running, stopping or still being created, so its files are in use
    virtual bool busy() const = 0;

    //What metadata.json keeps beyond what servers and clients share
    virtual QJsonObject extraMetadata() const;
    virtual void readExtraMetadata(const QJsonObject& arg_json);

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
    QDir dir() const;
    bool hasIcon() const;
    QUrl iconPath() const;
    QColor iconPrimaryColor() const;
    QColor iconSecondaryColor() const;
    bool favorited() const;
    QString statusMessage() const;

    void setName(const QString& arg_name);
    void setCreatedAt(const QDateTime& arg_at);
    void setVersionInfo(const VersionInfo& arg_info);
    void setFlavorInfo(const FlavorInfo& arg_info);
    void setJavaXms(const int arg_xms);
    void setJavaXmx(const int arg_xmx);
    void setJavaBinary(const QString& arg_javaBinary);
    void setJavaArgs(const QStringList& arg_args);
    void setDir(const QDir& arg_dir);
    void setHasIcon(const bool arg_has);
    void refreshIcon();
    void setFavorited(const bool arg_favorited);

    //Detail for the current status, such as installer progress
    void setStatusMessage(const QString& arg_message);

protected:
    //-----------------------------------------------------------------------
    // Protected Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit GameInstance(QObject* argp_parent = nullptr);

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
    QDir m_dir;
    bool m_hasIcon = false;
    quint64 m_iconRevision = 0;
    mutable bool m_iconColorsDirty = true;
    mutable QColor m_iconPrimaryColor;
    mutable QColor m_iconSecondaryColor;
    bool m_favorited = false;
    QString m_statusMessage;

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
    void dirChanged();
    void statusChanged();
    void hasIconChanged();
    void iconChanged();
    void favoritedChanged();
    void statusMessageChanged();
};
