//---------------------------------------------------------------------------
// Filename: NeoForgeManifestHandler.h
// Author: Charles Bassani
// Description: Parses and stores neoforge version manifest to database
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "src/flavor/FlavorManifestHandler_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class NeoForgeManifestHandler : public FlavorManifestHandler_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit NeoForgeManifestHandler(QObject* argp_parent = nullptr)
        : FlavorManifestHandler_Base(argp_parent) {}

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    FlavorInfo::eFlavors flavor() const override { return FlavorInfo::NEOFORGE; }
    bool parseManifest(const QByteArray& arg_data,
                       QList<VersionInfo>& arg_versions,
                       QString& arg_error) const override;
    bool parseSecondaries(const QByteArray& arg_data,
                          const QString& arg_version,
                          QStringList& arg_secondaries,
                          QString& arg_error) const override;

    static QString mavenBaseUrl();

    //NeoForge drops the leading "1." ("21.1.77" -> 1.21.1) and follows
    //year-based releases with an extra build part ("26.1.2.115" -> 26.1.2)
    static QString minecraftVersionFor(const QString& arg_loader);

    //Loaders targeting the Minecraft version, newest first
    static QStringList loadersFor(const QStringList& arg_loaders, const QString& arg_minecraftVersion);

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    QString mf_manifestUrl() const override;
    QString mf_secondariesUrl(const QString& arg_version) const override;
};
