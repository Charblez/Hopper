//---------------------------------------------------------------------------
// Filename: PlayerSession.h
// Author: Charles Bassani
// Description: Who a client is launched as, with the short-lived game token
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QMetaType>
#include <QString>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct PlayerSession
{
    QString name;
    QString uuid;           //Without dashes
    QString accessToken;    //Never logged, saved or shown
    QString xuid;
    QString clientId;
    bool offline = false;   //Placeholder player, or the last known one without a connection
};
Q_DECLARE_METATYPE(PlayerSession)
