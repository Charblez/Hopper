//---------------------------------------------------------------------------
// Filename: SideBarServerButton.qml
// Author: Charles Bassani
// Description: Radio button for favorited serveers
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRadioButton
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server
    property bool collapsed: false

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    indicator: null
    contentItem: null
    implicitHeight: ThemeManager.fieldHeightPx * 1.5
    radius: ThemeManager.innerRadiusPx / 2
    Layout.fillWidth: true

    backgroundColor: ThemeManager.surface1
    backgroundColorHovered: ThemeManager.surface2
    backgroundColorSelected: ThemeManager.surface2
    backgroundColorDisabled: backgroundColor

    borderColor: ThemeManager.surface1
    borderColorHovered: ThemeManager.surface3
    borderColorSelected: collapsed ? ThemeManager.primary0 : ThemeManager.surface3
    borderColorDisabled: borderColor

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerIcon
    {
        id: icon

        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: root.collapsed ? (parent.width - icon.width) / 2
                            : root.checked ? ThemeManager.contentSpacingPx + indicatorBar.x
                            : ThemeManager.contentSpacingPx

        serverName: server?.name ?? ""
        source: server?.iconPath ?? ""
        radius: ThemeManager.innerRadiusPx / 2
        implicitWidth: parent.height - ThemeManager.contentSpacingPx * 2
        implicitHeight: implicitWidth

        Behavior on anchors.leftMargin { StyledNumberAnimation {} }
    }

    StyledText
    {
        text: server?.name ?? ""
        opacity : root.collapsed ? 0.0 : 1.0
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: icon.right
        anchors.leftMargin: ThemeManager.contentSpacingPx
        anchors.right: parent.right
        anchors.rightMargin: ThemeManager.contentSpacingPx

        color: !root.enabled ? root.contentColorDisabled :
               root.checked ? root.contentColorSelected :
               root.hovered ? root.contentColorHovered :
               root.contentColor
    }

    Rectangle
    {
        id: indicatorBar

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: root.collapsed ? 0 : ThemeManager.contentSpacingPx
        anchors.topMargin: ThemeManager.contentSpacingPx
        anchors.bottomMargin: ThemeManager.contentSpacingPx

        implicitWidth: 3
        radius: 2
        color: ThemeManager.primary0
        opacity: root.checked && !root.collapsed ? 1.0 : 0.0

        Behavior on anchors.leftMargin { StyledNumberAnimation {} }
        Behavior on opacity { NumberAnimation { duration: root.transitionTime } }
    }
}
