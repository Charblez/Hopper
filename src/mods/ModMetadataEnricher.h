//---------------------------------------------------------------------------
// Filename: ModMetadataEnricher.h
// Author: Charles Bassani
// Description: Matches jars Hopper didn't install to Modrinth projects by SHA-1
//              and records what it finds in the sidecar
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QMultiHash>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QStringList>

#include "../network/NetworkTicket.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class InstalledModsModel;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModMetadataEnricher : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModMetadataEnricher(InstalledModsModel* argp_installedModel, QObject* argp_parent = nullptr);
    ~ModMetadataEnricher() override;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Starts a run from the event loop unless one is running or due
    void schedule();

    //Drops the current run and forgets which files were tried
    void reset();

    //Merges matched Modrinth versions and project details into sidecar entries
    static int applyMatches(QJsonObject* argp_files,
                            const QHash<QString, QJsonObject>& arg_versionsByFile,
                            const QHash<QString, QJsonObject>& arg_projects);

private:
    //-----------------------------------------------------------------------
    // Private Types
    //-----------------------------------------------------------------------
    struct Candidate
    {
        QString baseFileName;
        QString filePath;
        QString attemptKey;
        QString sha1;
    };

    //-----------------------------------------------------------------------
    // Private Constants
    //-----------------------------------------------------------------------
    static constexpr int PROJECT_BATCH_SIZE = 50;

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_start();
    void mf_beginFileLookup(const QList<Candidate>& arg_candidates, int arg_generation);
    void mf_pumpFileLookup();
    void mf_pumpProjectLookup();
    void mf_apply();
    void mf_endRun(bool arg_allowRetry);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    InstalledModsModel* mp_installedModel = nullptr;
    QPointer<NetworkTicket> mp_ticket;
    QStringList m_hashQueue;
    QMultiHash<QString, Candidate> m_candidates;
    QHash<QString, QJsonObject> m_versionsByFile;
    QStringList m_projectQueue;
    QHash<QString, QJsonObject> m_projects;
    QSet<QString> m_attemptedFiles;
    QSet<QString> m_runAttemptKeys;
    int m_failures = 0;
    int m_lookups = 0;
    bool m_scheduled = false;
    bool m_busy = false;
    int m_generation = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void modsChanged();
};
