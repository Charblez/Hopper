//---------------------------------------------------------------------------
// Filename: ServerDangerZone.qml
// Author: Charles Bassani
// Description: Strip with the world reset and server delete actions
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Rectangle
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server
    required property bool serverRunning

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: dangerRow.implicitHeight + ThemeManager.contentSpacingPx * 3
    radius: ThemeManager.outerRadiusPx
    color: ThemeManager.badFill
    border.color: Qt.rgba(ThemeManager.bad.r, ThemeManager.bad.g, ThemeManager.bad.b, 0.45)
    border.width: ThemeManager.borderWidthPx

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerConfirmationPopup
    {
        id: confirmationPopup
        server: root.server
    }

    StyledRowLayout
    {
        id: dangerRow
        anchors.fill: parent
        anchors.leftMargin: ThemeManager.contentSpacingPx * 2
        anchors.rightMargin: ThemeManager.contentSpacingPx * 2
        anchors.topMargin: ThemeManager.contentSpacingPx * 1.5
        anchors.bottomMargin: ThemeManager.contentSpacingPx * 1.5
        spacing: ThemeManager.contentSpacingPx * 1.25

        SvgIcon
        {
            source: "../../rsc/icons/alert.svg"
            size: 18
            color: ThemeManager.bad
        }

        StyledText
        {
            text: qsTr("Danger zone")
            color: ThemeManager.bad
            font.pixelSize: 15
            font.weight: Font.DemiBold
        }

        HorizontalSpacer {}

        StyledButton
        {
            implicitWidth: 130
            iconSize: 15
            iconSource: "../../rsc/icons/refresh.svg"
            text: qsTr("Reset world")
            secondary: true
            enabled: !root.serverRunning
            backgroundColor: ThemeManager.surface1
            backgroundColorHovered: ThemeManager.badFill
            borderColor: ThemeManager.bad
            borderColorHovered: ThemeManager.danger
            contentColor: ThemeManager.bad
            contentColorHovered: ThemeManager.contrast
            onClicked: confirmationPopup.confirmReset()

            StyledToolTip
            {
                visible: parent.hovered && root.serverRunning
                text: qsTr("Stop server first")
            }
        }

        StyledButton
        {
            implicitWidth: 138
            iconSize: 15
            iconSource: "../../rsc/icons/trash.svg"
            text: qsTr("Delete server")
            backgroundColor: ThemeManager.bad
            backgroundColorHovered: ThemeManager.danger
            borderColor: backgroundColor
            onClicked: confirmationPopup.confirmDelete()
        }
    }
}
