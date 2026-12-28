//---------------------------------------------------------------------------
// Filename: ServerShareAddress.qml
// Author: Charles Bassani
// Description: A server's share address and its copy-to-clipboard state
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
    required property Server server
    property string address: ServerManager.serverAddress(server.id)
    property bool isPublic: ServerManager.serverAddressIsPublic(server.id)
    property bool copied: false     //True for a moment after copying

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function copy()
    {
        copied = ServerManager.copyServerAddress(server.id)
        if(copied) copiedTimer.restart()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    readonly property Timer _copiedTimer: Timer
    {
        id: copiedTimer
        interval: 1800
        onTriggered: root.copied = false
    }

    readonly property Connections _networkConnections: Connections
    {
        target: ServerManager
        function onServerNetworkChanged(id)
        {
            if(id !== root.server.id) return
            root.address = ServerManager.serverAddress(id)
            root.isPublic = ServerManager.serverAddressIsPublic(id)
        }
    }
}
