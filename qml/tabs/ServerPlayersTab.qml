//---------------------------------------------------------------------------
// Filename: ServerPlayersTab.qml
// Author: Charles Bassani
// Description: Everyone who has played on the server, with a panel to
//              manage the selected player
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property date _now: new Date()        //Keeps "5 minutes ago" true
    readonly property bool _filtering: toolbar.text.length > 0
                                       || filteredPlayers.filter !== PlayerFilterProxyModel.ALL

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverPlayersTab"
    spacing: ThemeManager.contentSpacingPx * 1.5

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: playerManager
        function onActionFinished(success, message) { NotificationManager.show(message, success ? "good" : "bad") }
    }

    //-----------------------------------------------------------------------
    // Models & Popups
    //-----------------------------------------------------------------------
    PlayerManager
    {
        id: playerManager
        objectName: "playerManager"
        server: root.server
    }

    PlayerFilterProxyModel
    {
        id: filteredPlayers
        sourceModel: playerManager.players
        searchText: toolbar.text
    }

    PlayerActionPopup
    {
        id: actionPopup
        manager: playerManager
    }

    Timer
    {
        interval: 30000
        repeat: true
        running: root.visible
        triggeredOnStart: true
        onTriggered: root._now = new Date()
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledColumnLayout /* List */
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: ThemeManager.contentSpacingPx

        PageToolbar
        {
            id: toolbar
            searchName: "playersSearch"
            resultText: filteredPlayers.count === 1 ? qsTr("1 player") : qsTr("%1 players").arg(filteredPlayers.count)

            IconButton
            {
                objectName: "playersWhitelistAdd"
                implicitWidth: ThemeManager.fieldHeightPx
                implicitHeight: ThemeManager.fieldHeightPx
                enabled: playerManager.editable && !playerManager.busy
                iconSource: "../../rsc/icons/plus.svg"
                toolTipText: qsTr("Add to whitelist")
                onClicked: actionPopup.askWhitelist()
            }
        }

        PlayerFilterRow
        {
            Layout.fillWidth: true
            filter: filteredPlayers.filter
            onChosen: (filter) => filteredPlayers.filter = filter
        }

        FeedbackBanner /* Unreadable Lists */
        {
            objectName: "playersProblem"
            kind: "bad"
            text: playerManager.problem
        }

        FeedbackBanner /* Whitelist Off */
        {
            objectName: "playersWhitelistOff"
            text: filteredPlayers.filter === PlayerFilterProxyModel.WHITELISTED && !playerManager.whitelistOn
                  ? qsTr("The whitelist is off, so anyone can join.") : ""

            StyledButton
            {
                objectName: "playersWhitelistOn"
                implicitWidth: 80
                implicitHeight: 28
                enabled: playerManager.editable && !playerManager.busy
                secondary: true
                text: qsTr("Turn on")
                onClicked: playerManager.turnWhitelistOn()
            }
        }

        Item
        {
            Layout.fillWidth: true
            Layout.fillHeight: true

            RowListView
            {
                id: playerList
                objectName: "playerList"
                anchors.fill: parent
                model: filteredPlayers

                delegate: PlayerRow
                {
                    id: playerRow
                    required property string playerKey
                    required property string uuid
                    required playerName
                    required skin
                    required online
                    required op
                    required whitelisted
                    required banned
                    required lastSeen

                    width: playerList.rowWidth
                    now: root._now
                    selected: playerManager.selectedKey === playerKey
                    onClicked: playerManager.selectedKey = selected ? "" : playerKey

                    //Rows exist only while near the screen, so only those skins load
                    Component.onCompleted: playerManager.requestSkin(uuid)
                }
            }

            EmptyState
            {
                anchors.centerIn: parent
                visible: playerList.count === 0
                iconSource: root._filtering ? "../../rsc/icons/search.svg" : "../../rsc/icons/users.svg"
                message: root._filtering ? qsTr("No matching players") : qsTr("Nobody has joined yet")
            }
        }
    }

    PlayerDetailsPanel
    {
        Layout.preferredWidth: 290
        Layout.fillHeight: true
        visible: playerManager.selectedKey.length > 0
        manager: playerManager
        now: root._now
        onKickRequested: actionPopup.askKick(playerManager.selectedKey, playerManager.selected.name)
        onBanRequested: actionPopup.askBan(playerManager.selectedKey, playerManager.selected.name)
    }
}
