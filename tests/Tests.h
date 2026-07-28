//---------------------------------------------------------------------------
// Filename: Tests.h
// Author: Charles Bassani
// Description: File for all tests
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include "../src/server/ServerCreationHandler.h"
#include "../src/server/ServerFetcher.h"
#include "../src/version/VersionInfo.h"
#include "../src/flavor/FlavorInfo.h"
#include "../src/core/Logging.h"
#include "../src/server/ServerProcessHandler.h"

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
                                   fInfo);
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

void test_runServer()
{
    QList<Server*>* p_servers = ServerFetcher::fetchServers();

    if(p_servers->length() > 0)
    {
        //Create handler around first server
        Server* p_server = (*p_servers)[0];
        qDebug() << p_server->status();
        if(p_server->status() != Server::DOWN) return;

        ServerProcessHandler* p_handler = new ServerProcessHandler(*p_server);

        QObject::connect(p_handler, &ServerProcessHandler::stdOutReady, [](const QByteArray& arg_data){
            qDebug() << arg_data;
        });

        QObject::connect(p_handler, &ServerProcessHandler::stdErrReady, [](const QByteArray& arg_data){
            qDebug() << arg_data;
        });

        QObject::connect(p_handler, &ServerProcessHandler::serverStarted, [p_handler](){
            qDebug() << "Server started -> stopping";
            p_handler->stop();
        });

        QObject::connect(p_handler, &ServerProcessHandler::serverStopped, [p_handler](){
            qDebug() << "Server stopped";
            p_handler->deleteLater();
        });

        QObject::connect(p_handler, &ServerProcessHandler::serverCrashed, [p_handler](){
            qCritical() << "server crashed";
            p_handler->deleteLater();
        });

        p_handler->start();
    }
}