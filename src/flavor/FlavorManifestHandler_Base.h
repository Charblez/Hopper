//---------------------------------------------------------------------------
// Filename: FlavorManifestHandler_Base.h
// Author: Charles Bassani
// Description: Base class for flavor manifest handlers. Owns fetching and
//              storing; flavors only supply URLs and parsers.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QList>
#include <QStringList>

#include "../flavor/FlavorInfo.h"
#include "../version/VersionInfo.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FlavorManifestHandler_Base : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit FlavorManifestHandler_Base(QObject* argp_parent = nullptr)
        : QObject(argp_parent) {}
    virtual ~FlavorManifestHandler_Base() = default;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Fetches the flavor's version list and replaces the stored copy
    void updateManifest();

    //Fetches the builds/loaders available for one version, newest first
    void fetchSecondaries(const QString& arg_version);

    bool isUpdating() const { return m_updating; }
    QString flavorName() const { return FlavorInfo{flavor()}.flavorString(); }

    //-----------------------------------------------------------------------
    // Virtual Functions
    //-----------------------------------------------------------------------
    virtual FlavorInfo::eFlavors flavor() const = 0;

    //Parsers are public so they can be exercised without the network
    virtual bool parseManifest(const QByteArray& arg_data,
                               QList<VersionInfo>& arg_versions,
                               QString& arg_error) const = 0;

    virtual bool parseSecondaries(const QByteArray& arg_data,
                                  const QString& arg_version,
                                  QStringList& arg_secondaries,
                                  QString& arg_error) const;

protected:
    //-----------------------------------------------------------------------
    // Virtual Functions
    //-----------------------------------------------------------------------
    virtual QString mf_manifestUrl() const = 0;

    //Empty when the flavor has no per-version choices
    virtual QString mf_secondariesUrl(const QString& arg_version) const;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_failUpdate(const QString& arg_reason);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    bool m_updating = false;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void manifestUpdated();
    void manifestUpdateFailed(const QString& arg_reason);
    void secondariesFetched(const QString& arg_version, const QStringList& arg_secondaries);
    void secondariesFetchFailed(const QString& arg_version, const QString& arg_reason);
};
