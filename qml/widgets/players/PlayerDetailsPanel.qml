//---------------------------------------------------------------------------
// Filename: PlayerDetailsPanel.qml
// Author: Charles Bassani
// Description: Side panel about one player: skin, actions, history
//              and chat
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

import "PlayerText.js" as PlayerText

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ContainerRect
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property PlayerManager manager
    property date now: new Date()

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    //Kept while the panel is hidden, so it doesn't go blank first
    property var _player: ({})
    property string _lastKey: ""
    property real _contentShift: 0
    property real _contentOpacity: 1.0

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal kickRequested()
    signal banRequested()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _statusText()
    {
        if(root._player.online) return qsTr("Online")
        if(!root._player.banned) return qsTr("Offline")
        return root._player.banReason ? qsTr("Banned: %1").arg(root._player.banReason) : qsTr("Banned")
    }

    function _update()
    {
        const next = root.manager.selected
        if(next.name === undefined)
        {
            root._lastKey = ""
            return
        }

        const nextKey = next.key || ""
        const switched = root._lastKey.length > 0 && root._lastKey !== nextKey && root.visible
        root._lastKey = nextKey
        root._player = next
        if(switched) switchAnimation.restart()
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: root.manager
        function onSelectedChanged() { root._update() }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "playerDetailsPanel"
    color: ThemeManager.surface1
    Component.onCompleted: root._update()

    ParallelAnimation /* Subtle cross-fade when switching directly between players */
    {
        id: switchAnimation

        NumberAnimation
        {
            target: root
            property: "_contentOpacity"
            from: 0.3
            to: 1.0
            duration: Math.round(ThemeManager.transitionTime * 1.2)
            easing.type: Easing.OutCubic
        }

        NumberAnimation
        {
            target: root
            property: "_contentShift"
            from: 10
            to: 0
            duration: Math.round(ThemeManager.transitionTime * 1.2)
            easing.type: Easing.OutCubic
        }
    }

    //-----------------------------------------------------------------------
    // Reusable Fact Component
    //-----------------------------------------------------------------------
    component Fact: StyledRowLayout
    {
        property alias label: factLabel.text
        property alias value: factValue.text
        Layout.fillWidth: true

        StyledText
        {
            id: factLabel
            Layout.fillWidth: true
            font: ThemeManager.captionFont
            color: ThemeManager.contrastDull
        }

        StyledText
        {
            id: factValue
            font: ThemeManager.captionFont
        }
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ScrollView
    {
        id: scroll
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx * 2
        contentWidth: availableWidth
        clip: true

        StyledColumnLayout
        {
            width: scroll.availableWidth
            spacing: ThemeManager.contentSpacingPx * 1.5
            opacity: root._contentOpacity
            transform: Translate { y: root._contentShift }

            StyledRowLayout /* Name & Status */
            {
                Layout.fillWidth: true

                StyledColumnLayout
                {
                    Layout.fillWidth: true
                    spacing: 2

                    StyledText
                    {
                        Layout.fillWidth: true
                        text: root._player.name || ""
                        textFormat: Text.PlainText
                        font: ThemeManager.headingFont
                        wrapMode: Text.WrapAnywhere
                        elide: Text.ElideNone
                    }

                    StyledText
                    {
                        Layout.fillWidth: true
                        text: root._statusText()
                        textFormat: Text.PlainText
                        font: ThemeManager.captionFont
                        wrapMode: Text.Wrap
                        elide: Text.ElideNone
                        color: root._player.online ? ThemeManager.good
                             : root._player.banned ? ThemeManager.bad
                             : ThemeManager.contrastDull
                    }
                }

                IconButton
                {
                    objectName: "playerDetailsClose"
                    Layout.alignment: Qt.AlignTop
                    iconSource: "../../rsc/icons/cross.svg"
                    toolTipText: qsTr("Close")
                    onClicked: root.manager.selectedKey = ""
                }
            }

            PlayerSkinView
            {
                Layout.fillWidth: true
                Layout.preferredHeight: 160
                visible: ready
                skin: root._player.skin || ""
                slim: root._player.slimSkin === true
            }

            PlayerActions
            {
                Layout.fillWidth: true
                player: root._player
                available: root.manager.editable && !root.manager.busy
                onOpRequested: (op) => root.manager.setOp(root._player.key, op)
                onWhitelistRequested: (listed) => root.manager.setWhitelisted(root._player.key, listed)
                onKickRequested: root.kickRequested()
                onBanRequested: root.banRequested()
                onUnbanRequested: root.manager.unban(root._player.key)
            }

            Separator {}

            StyledColumnLayout /* History */
            {
                Layout.fillWidth: true

                Fact
                {
                    label: qsTr("Playtime")
                    value: PlayerText.isDate(root._player.firstSeen)
                           ? PlayerText.duration(PlayerText.playedSeconds(root._player, root.now)) : qsTr("Unknown")
                }

                Fact
                {
                    label: qsTr("Tracked since")
                    value: PlayerText.day(root._player.firstSeen)
                }

                Fact
                {
                    label: qsTr("Last seen")
                    value: root._player.online ? qsTr("Now") : PlayerText.ago(root._player.lastSeen, root.now)
                }
            }

            Separator { visible: chat.visible }

            PlayerChat
            {
                id: chat
                Layout.fillWidth: true
                visible: lines.length > 0
                lines: root._player.chat || []
            }
        }
    }
}
