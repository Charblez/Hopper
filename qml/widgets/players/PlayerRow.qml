//---------------------------------------------------------------------------
// Filename: PlayerRow.qml
// Author: Charles Bassani
// Description: One player in the list: face, name, status and roles
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

import "PlayerText.js" as PlayerText

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Rectangle
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string playerName: ""
    property url skin: ""
    property bool online: false
    property bool op: false
    property bool whitelisted: false
    property bool banned: false
    property var lastSeen
    property date now: new Date()
    property bool selected: false

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal clicked()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _status()
    {
        if(root.online) return qsTr("Online")
        if(root.banned) return qsTr("Banned")
        return PlayerText.isDate(root.lastSeen) ? qsTr("Last seen %1").arg(PlayerText.ago(root.lastSeen, root.now))
                                                : qsTr("Not seen yet")
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: 56
    radius: ThemeManager.innerRadiusPx
    color: root.selected ? ThemeManager.primaryFill : ThemeManager.surface1
    border.width: ThemeManager.borderWidthPx
    border.color: root.selected || rowHover.hovered ? ThemeManager.primary0 : ThemeManager.surface2

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on color { StyledColorAnimation {} }
    Behavior on border.color { StyledColorAnimation {} }

    //-----------------------------------------------------------------------
    // Reusable Role Icon Component
    //-----------------------------------------------------------------------
    component RoleIcon: Item
    {
        property alias source: icon.source
        property alias color: icon.color
        property string label: ""

        Layout.alignment: Qt.AlignVCenter
        implicitWidth: 24
        implicitHeight: 24

        SvgIcon
        {
            id: icon
            anchors.centerIn: parent
            size: 16
        }

        HoverHandler { id: iconHover }

        StyledToolTip
        {
            visible: iconHover.hovered
            text: parent.label
        }
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    HoverHandler { id: rowHover }

    MouseArea
    {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }

    StyledRowLayout
    {
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx
        spacing: ThemeManager.contentSpacingPx * 1.5

        PlayerHead
        {
            Layout.preferredWidth: 36
            Layout.preferredHeight: 36
            Layout.alignment: Qt.AlignVCenter
            opacity: root.online ? 1.0 : 0.5
            playerName: root.playerName
            skin: root.skin
        }

        StyledColumnLayout /* Name & Status */
        {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: 2

            StyledText
            {
                Layout.fillWidth: true
                text: root.playerName
                textFormat: Text.PlainText
                font: ThemeManager.subheadingFont
                color: root.banned ? ThemeManager.bad : root.online ? ThemeManager.contrast : ThemeManager.contrastDull
            }

            StyledText
            {
                Layout.fillWidth: true
                text: root._status()
                font: ThemeManager.captionFont
                color: root.online ? ThemeManager.good : ThemeManager.contrastDull
            }
        }

        RoleIcon
        {
            visible: root.op
            source: "../../rsc/icons/shield.svg"
            color: ThemeManager.primary1
            label: qsTr("Operator")
        }

        RoleIcon
        {
            visible: root.whitelisted
            source: "../../rsc/icons/userCheck.svg"
            color: ThemeManager.contrastDull
            label: qsTr("Whitelisted")
        }

        RoleIcon
        {
            visible: root.banned
            source: "../../rsc/icons/ban.svg"
            color: ThemeManager.bad
            label: qsTr("Banned")
        }
    }
}
