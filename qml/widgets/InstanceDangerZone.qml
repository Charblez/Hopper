//---------------------------------------------------------------------------
// Filename: InstanceDangerZone.qml
// Author: Charles Bassani
// Description: Strip with the delete action, and the world reset of servers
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
    required property GameInstance instance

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
    InstanceControls
    {
        id: controls
        instance: root.instance
    }

    InstanceConfirmationPopup
    {
        id: confirmationPopup
        instance: root.instance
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
            font: ThemeManager.subheadingFont
        }

        HorizontalSpacer {}

        StyledButton
        {
            visible: !root.instance.isClient
            implicitWidth: 130
            iconSize: 15
            iconSource: "../../rsc/icons/refresh.svg"
            text: qsTr("Reset world")
            secondary: true
            enabled: !controls.stoppable
            backgroundColor: ThemeManager.surface1
            backgroundColorHovered: ThemeManager.badFill
            borderColor: ThemeManager.bad
            borderColorHovered: ThemeManager.danger
            contentColor: ThemeManager.bad
            contentColorHovered: ThemeManager.contrast
            onClicked: confirmationPopup.confirmReset()

            StyledToolTip
            {
                visible: parent.hovered && controls.stoppable
                text: qsTr("Stop server first")
            }
        }

        StyledButton
        {
            objectName: "deleteInstanceButton"
            implicitWidth: 138
            iconSize: 15
            iconSource: "../../rsc/icons/trash.svg"
            text: root.instance.isClient ? qsTr("Delete client") : qsTr("Delete server")
            backgroundColor: ThemeManager.bad
            backgroundColorHovered: ThemeManager.danger
            borderColor: backgroundColor
            onClicked: confirmationPopup.confirmDelete()
        }
    }
}
