//---------------------------------------------------------------------------
// Filename: ForgeManifestHandler.h
// Author: Charles Bassani
// Description: Parses and stores forge version manifest to database
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "src/flavor/FlavorManifestHandler_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ForgeManifestHandler : public FlavorManifestHandler_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ForgeManifestHandler(QObject* argp_parent = nullptr)
        : FlavorManifestHandler_Base(argp_parent) {}

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    FlavorInfo::eFlavors flavor() const override { return FlavorInfo::FORGE; }
    bool parseManifest(const QByteArray& arg_data,
                       QList<VersionInfo>& arg_versions,
                       QString& arg_error) const override;
    bool parseSecondaries(const QByteArray& arg_data,
                          const QString& arg_version,
                          QStringList& arg_secondaries,
                          QString& arg_error) const override;

    static QString mavenBaseUrl();

    //Forge artifacts are "<minecraft>-<forge>[-<branch>]"
    static QString minecraftVersionFor(const QString& arg_artifact);

    //Artifacts targeting the Minecraft version, newest first
    static QStringList artifactsFor(const QStringList& arg_artifacts, const QString& arg_minecraftVersion);

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    QString mf_manifestUrl() const override;
    QString mf_secondariesUrl(const QString& arg_version) const override;
};
