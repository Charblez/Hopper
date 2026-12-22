//---------------------------------------------------------------------------
// Filename: ModDetailsLoader.h
// Author: Charles Bassani
// Description: Loads one project's full page for the mod browser
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantMap>

#include "../network/NetworkTicket.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModDetailsLoader : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModDetailsLoader(QObject* argp_parent = nullptr);
    ~ModDetailsLoader() override;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Replaces any load still running; answered through ready
    void fetch(const QString& arg_projectIdOrSlug, const QString& arg_source);
    void cancel();

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_fetchModrinth(const QString& arg_key);
    void mf_fetchCurseForge(const QString& arg_key);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<NetworkTicket> mp_ticket;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void ready(const QString& arg_projectIdOrSlug, const QVariantMap& arg_details);
    void errorOccurred(const QString& arg_message);
};
