//---------------------------------------------------------------------------
// Filename: ClientModeTests.h
// Author: Charles Bassani
// Description: The side bar's switch between servers and clients
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ClientModeTests : public QObject
{
    Q_OBJECT

private slots:
    void switchesAndRemembers();
};
