//---------------------------------------------------------------------------
// Filename: VanillaManifestHandler.h
// Author: Charles Bassani
// Description: Parses and stores vanilla version manifest to database
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------\

#include <QString>

#include "FlavorManifestHandler_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class VanillaManifestHandler : public FlavorManifestHandler_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    FlavorInfo::eFlavors flavor() const override;
    void updateManifest() override;
    QStringList fetchSecondaries(const QString& arg_version) override;

private slots:
    //-----------------------------------------------------------------------
    // Private Slots
    //-----------------------------------------------------------------------
    void ms_onManifestFetched(const QByteArray& arg_data);
};