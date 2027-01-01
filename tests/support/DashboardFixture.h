//---------------------------------------------------------------------------
// Filename: DashboardFixture.h
// Author: Charles Bassani
// Description: The QML engine and realistic Paper server shared by the
//              dashboard test classes
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QQmlEngine>
#include <QTemporaryDir>

#include "src/core/Bootstrapper.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Server;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class DashboardFixture
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Every class calls this from initTestCase, so any of them can run alone.
    //Does the work once; a failure fails the calling class.
    void setUp();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QQmlEngine& engine();
    Server* server() const;

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    //Instance singletons can only serve one engine
    QQmlEngine m_engine;
    Bootstrapper m_bootstrapper;
    Server* mp_server = nullptr;
    QTemporaryDir m_serversDir;
    QTemporaryDir m_clientsDir;
    bool m_ready = false;
};
