//---------------------------------------------------------------------------
// Filename: ModUpdateChecker.h
// Author: Charles Bassani
// Description: Looks up the newest compatible version of every installed jar that
//              is matched to a project
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>

#include "../network/NetworkTicket.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class InstalledModsModel;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModUpdateChecker : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModUpdateChecker(InstalledModsModel* argp_installedModel, QObject* argp_parent = nullptr);
    ~ModUpdateChecker() override;

    //-----------------------------------------------------------------------
    // Types
    //-----------------------------------------------------------------------
    struct UpdateResult
    {
        bool ok = false;
        bool hasUpdate = false;
        QString latestVersionId;
        QString latestVersionName;
    };

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Results land in the installed model, one file at a time
    void start();
    void cancel();

    //Evaluates a Modrinth or CurseForge versions reply against an installed id
    static UpdateResult evaluateReply(const QByteArray& arg_data,
                                      const QString& arg_source,
                                      const QString& arg_installedVersionId);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    bool checking() const;

private:
    //-----------------------------------------------------------------------
    // Private Types
    //-----------------------------------------------------------------------
    struct Task
    {
        QString fileName;
        QString projectId;
        QString source;
    };

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_pump();
    void mf_onReply(const QByteArray& arg_data);
    void mf_finish();
    void mf_warnMalformed() const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    InstalledModsModel* mp_installedModel = nullptr;
    QPointer<NetworkTicket> mp_ticket;
    QList<Task> m_queue;
    Task m_current;
    QJsonObject m_sidecar;
    bool m_checking = false;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void checkingChanged();
};
