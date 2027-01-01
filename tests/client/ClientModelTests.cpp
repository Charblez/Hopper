//---------------------------------------------------------------------------
// Filename: ClientModelTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientModelTests.h"
//---------------------------------------------------------------------------

#include <QSignalSpy>
#include <QtTest/QTest>

#include "src/client/Client.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void ClientModelTests::statusDecidesBusy()
{
    Client client;
    QSignalSpy changed(&client, &GameInstance::statusChanged);
    QVERIFY(client.isClient());
    client.setStatus(Client::STOPPED);
    QVERIFY(!client.busy());
    client.setStatus(Client::PREPARING);
    QVERIFY(client.busy());
    client.setStatus(Client::RUNNING);
    QVERIFY(client.busy());
    client.setStatus(Client::CRASHED);
    QVERIFY(!client.busy());
    QCOMPARE(changed.count(), 4);
}
