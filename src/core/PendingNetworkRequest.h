//---------------------------------------------------------------------------
// Filename: PendingNetworkRequest.h
// Author: Charles Bassani
// Description: Data container for a network request
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QFile>
#include <QNetworkRequest>
#include <QString>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct PendingNetworkRequest
{
    QNetworkRequest request;
    bool isPost = false;
    bool writeFile = false;
    QFile* p_file;
    QByteArray data;
    quint64 id;
};
