//---------------------------------------------------------------------------
// Filename: .h
// Author: Charles Bassani
// Description:
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

#include "FlavorInfo.h"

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
    // Virtual Functions
    //-----------------------------------------------------------------------
    virtual FlavorInfo::eFlavors flavor() const = 0;
    virtual void updateManifest() = 0;
    virtual QStringList fetchSecondaries(const QString& arg_version) = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void manifestUpdated();
    void manifestUpdateFailed(const QString& arg_reason);
    void secondariesFetched(QStringList arg_secondaries);
    void secondariesFetchFailed(const QString& arg_reason);
};
