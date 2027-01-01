//---------------------------------------------------------------------------
// Filename: InstanceControls.qml
// Author: Charles Bassani
// Description: What the views can do with a server or a client, and where
//              it stands, so they don't need to know which one they show
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
QtObject
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property GameInstance instance
    readonly property Server server: instance as Server
    readonly property Client client: instance as Client

    readonly property bool preparing: client !== null && client.status === Client.PREPARING
    readonly property bool startable: server ? server.status === Server.STOPPED || server.status === Server.CRASHED
                                      : client ? client.status === Client.STOPPED || client.status === Client.CRASHED
                                      : false
    readonly property bool stoppable: server ? server.status === Server.RUNNING
                                               || server.status === Server.STARTING
                                               || server.status === Server.STOPPING
                                      : client ? client.status === Client.RUNNING || preparing
                                      : false

    //What a long task such as an installer is doing, empty when idle
    readonly property string activity: server ? (server.status === Server.GENERATING ? server.statusMessage : "")
                                       : preparing ? client.statusMessage || qsTr("Preparing files") : ""

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property QtObject _list: client ? ClientManager.clientListModel : ServerManager.serverListModel

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function start()
    {
        if(client) ClientManager.launchClient(client.id)
        else ServerManager.startServer(server.id)
    }

    function stop()
    {
        if(client) ClientManager.stopClient(client.id)
        else ServerManager.stopServer(server.id)
    }

    function setFavorited(favorited)
    {
        instance.favorited = favorited
        if(client) ClientManager.updateClientMetadata(client.id)
        else ServerManager.updateServerMetadata(server.id)
    }

    //Its own name in another case is fine too
    function canRename(name)
    {
        const trimmed = name.trim()
        return trimmed.length > 0 && (!_list.containsName(trimmed)
                                      || trimmed.toLowerCase() === instance.name.toLowerCase())
    }

    function rename(name)
    {
        return client ? ClientManager.renameClient(client.id, name) : ServerManager.renameServer(server.id, name)
    }

    function saveJava(javaBinary, minimumMb, maximumMb, javaArgs)
    {
        return client ? ClientManager.updateJavaSettings(client.id, javaBinary, minimumMb, maximumMb, javaArgs)
                      : ServerManager.updateJavaSettings(server.id, javaBinary, minimumMb, maximumMb, javaArgs)
    }

    function remove(confirmation)
    {
        return client ? ClientManager.deleteClient(client.id, confirmation)
                      : ServerManager.deleteServer(server.id, confirmation)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
}
