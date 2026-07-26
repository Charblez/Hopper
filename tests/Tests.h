//---------------------------------------------------------------------------
// Filename: Tests.h
// Author: Charles Bassani
// Description: File for all tests
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "../src/server/ServerCreationHandler.h"
#include "../src/server/ServerFetcher.h"
#include "../src/version/VersionInfo.h"
#include "../src/flavor/FlavorInfo.h"
#include "../src/core/Logging.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void test_serverCreation()
{
    //Create server handler
    ServerCreationHandler* sch = new ServerCreationHandler();

    //Connect handler signals
    QObject::connect(sch, &ServerCreationHandler::serverCreationFailed, [](const QString& arg_msg){
        qCCritical(TEST) << "Server creation failed:" << arg_msg;
    });

    QObject::connect(sch, &ServerCreationHandler::serverCreated, [](){
        qCWarning(TEST) << "Server created";
    });

    QObject::connect(sch, &ServerCreationHandler::pendingEulaSignage, [sch](){
        sch->signEula();
    });

    //Create fake version and flavor infos
    VersionInfo vInfo;
    vInfo.version = "26.2";

    FlavorInfo fInfo;
    fInfo.flavor = FlavorInfo::VANILLA;

    //Create server
    Server* p_server = sch->create("Creation Test",
                                   vInfo,
                                   fInfo,
                                   QUrl("C:/Users/Charlie/Downloads/Goose.png"));
}

void test_fetchServers()
{
    QList<Server*>* p_servers = ServerFetcher::fetchServers();

    if(p_servers)
    {
        for(const Server* p_server : *p_servers)
        {
            if(p_server)
            {
                qCDebug(TEST) << p_server->name();
            }
        }
    }
}