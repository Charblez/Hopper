//---------------------------------------------------------------------------
// Filename: PlayerSkins.h
// Author: Charles Bassani
// Description: Downloads and caches the skins of the players on screen
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QUrl>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PlayerSkins : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    struct Skin
    {
        QUrl url;
        bool slim = false;    //Three pixel wide arms
    };

    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr int MAX_BYTES = 256 * 1024;

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit PlayerSkins(QObject* argp_parent = nullptr);
    PlayerSkins(const QString& arg_baseUrl, const QString& arg_cacheDir, QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Uses the cached copy and downloads when it is missing or old. Ids that
    //aren't Mojang accounts have no skin to download.
    void request(const QString& arg_uuid);

    //Empty until ready() named the player
    Skin skin(const QString& arg_uuid) const;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    QString mf_path(const QString& arg_uuid) const;
    bool mf_loadCached(const QString& arg_uuid);
    void mf_download(const QString& arg_uuid);
    void mf_store(const QString& arg_uuid, const QByteArray& arg_data);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_baseUrl;
    QString m_cacheDir;
    QHash<QString, Skin> m_skins;
    QSet<QString> m_downloading;
    QHash<QString, QElapsedTimer> m_failed;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void ready(const QString& arg_uuid);
};
