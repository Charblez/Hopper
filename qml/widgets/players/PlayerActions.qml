//---------------------------------------------------------------------------
// Filename: PlayerActions.qml
// Author: Charles Bassani
// Description: Op, whitelist, kick and ban buttons for one player
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
GridLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property var player
    property bool available: true         //Whether the server accepts changes now

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal opRequested(bool op)
    signal whitelistRequested(bool listed)
    signal kickRequested()
    signal banRequested()
    signal unbanRequested()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    columns: 2
    columnSpacing: ThemeManager.contentSpacingPx
    rowSpacing: ThemeManager.contentSpacingPx

    //-----------------------------------------------------------------------
    // Reusable Action Button Component
    //-----------------------------------------------------------------------
    component ActionButton: StyledButton
    {
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        enabled: root.available
        secondary: true
        iconSize: 15
    }

    component DangerButton: ActionButton
    {
        contentColor: ThemeManager.bad
        contentColorHovered: ThemeManager.bad
        backgroundColorHovered: ThemeManager.badFill
        borderColorHovered: ThemeManager.bad
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ActionButton
    {
        objectName: "playerOpButton"
        iconSource: "../../rsc/icons/shield.svg"
        text: root.player.op ? qsTr("Remove op") : qsTr("Make op")
        onClicked: root.opRequested(!root.player.op)
    }

    ActionButton
    {
        objectName: "playerWhitelistButton"
        iconSource: "../../rsc/icons/userCheck.svg"
        text: root.player.whitelisted ? qsTr("Unwhitelist") : qsTr("Whitelist")
        onClicked: root.whitelistRequested(!root.player.whitelisted)
    }

    DangerButton
    {
        objectName: "playerKickButton"
        enabled: root.available && root.player.online === true
        iconSource: "../../rsc/icons/logOut.svg"
        text: qsTr("Kick")
        onClicked: root.kickRequested()
    }

    DangerButton
    {
        objectName: "playerBanButton"
        visible: !root.player.banned
        iconSource: "../../rsc/icons/ban.svg"
        text: qsTr("Ban")
        onClicked: root.banRequested()
    }

    ActionButton
    {
        objectName: "playerUnbanButton"
        visible: root.player.banned === true
        iconSource: "../../rsc/icons/undo.svg"
        text: qsTr("Unban")
        onClicked: root.unbanRequested()
    }
}
