//---------------------------------------------------------------------------
// Filename: PurpurManifestHandler.h
// Author: Charles Bassani
// Description: Parses and stores purpur version manifest to database
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "src/flavor/FlavorManifestHandler_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PurpurManifestHandler : public FlavorManifestHandler_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit PurpurManifestHandler(QObject* argp_parent = nullptr)
        : FlavorManifestHandler_Base(argp_parent) {}

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    FlavorInfo::eFlavors flavor() const override { return FlavorInfo::PURPUR; }
    bool parseManifest(const QByteArray& arg_data,
                       QList<VersionInfo>& arg_versions,
                       QString& arg_error) const override;
    bool parseSecondaries(const QByteArray& arg_data,
                          const QString& arg_version,
                          QStringList& arg_secondaries,
                          QString& arg_error) const override;

    static QString projectUrl();

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    QString mf_manifestUrl() const override;
    QString mf_secondariesUrl(const QString& arg_version) const override;
};
