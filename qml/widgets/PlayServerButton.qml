//---------------------------------------------------------------------------
// Filename: PlayServerButton.qml
// Author: Charles Bassani
// Description: Joins the running server with its own client, or offers to
//              create that client first
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property Client _client: ClientManager.clientForServer(server)
    readonly property bool _running: server.status === Server.RUNNING
    readonly property bool _busy: _client !== null && _client.busy

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: ClientManager
        function onServerClientsChanged() { root._client = ClientManager.clientForServer(root.server) }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitWidth: button.implicitWidth
    implicitHeight: button.implicitHeight

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    CreateServerClientPopup
    {
        id: createPopup
        server: root.server
    }

    //On the item, since a disabled button doesn't notice the mouse
    HoverHandler { id: hover }

    StyledToolTip
    {
        visible: hover.hovered
        text: !root._running ? qsTr("Start the server to play")
              : !root._busy ? qsTr("Play")
              : root._client.status === Client.RUNNING ? qsTr("Already playing")
              : qsTr("Preparing its client")
    }

    StyledButton
    {
        id: button
        objectName: "playServerButton"
        anchors.fill: parent
        implicitWidth: ThemeManager.fieldHeightPx * 1.75
        implicitHeight: implicitWidth
        enabled: root._running && !root._busy
        iconSource: "../../rsc/icons/gamepad.svg"
        iconSize: 24
        Accessible.name: qsTr("Play")
        onClicked: root._client ? ClientManager.playServer(root.server) : createPopup.open()
    }
}
