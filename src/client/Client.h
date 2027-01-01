//---------------------------------------------------------------------------
// Filename: Client.h
// Author: Charles Bassani
// Description: Minecraft client with its own folder, launched by Hopper
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "../instance/GameInstance.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class Client : public GameInstance
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(Client::eClientStatus status READ status NOTIFY statusChanged)
    Q_PROPERTY(qreal progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString linkedServer READ linkedServer NOTIFY linkedServerChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum eClientStatus
    {
        STOPPED = 0,
        PREPARING,      //Downloading or checking files, when created or launched
        RUNNING,
        CRASHED,
        NONE
    };
    Q_ENUM(eClientStatus)

    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit Client(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    bool isClient() const override;
    bool busy() const override;
    QJsonObject extraMetadata() const override;
    void readExtraMetadata(const QJsonObject& arg_json) override;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    eClientStatus status() const;

    //0 to 1 while PREPARING, -1 when the amount of work isn't known
    qreal progress() const;

    //Folder name of the server its Play button launches, empty for none
    QString linkedServer() const;

    void setStatus(eClientStatus arg_status);
    void setProgress(qreal arg_progress);
    void setLinkedServer(const QString& arg_folderName);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    eClientStatus m_status = NONE;
    qreal m_progress = -1;
    QString m_linkedServer;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void progressChanged();
    void linkedServerChanged();
};
