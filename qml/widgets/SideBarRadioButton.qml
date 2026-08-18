//---------------------------------------------------------------------------
// Filename: SideBarRadioButton.qml
// Author: Charles Bassani
// Description: Radio button for sidebar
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
RadioButton
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    hoverEnabled: true
    implicitHeight: ThemeManager.fieldHeightPx
    Layout.fillWidth: true

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    background: Rectangle
    {
        id: buttonBackground
        radius: ThemeManager.innerRadiusPx / 2
        color: !root.enabled ? root.backgroundColorDisabled :
               root.checked ? root.backgroundColorSelected :
               root.hovered ? root.backgroundColorHovered :
               root.backgroundColor

        border.color: !root.enabled ? root.borderColorDisabled :
                      root.checked ? root.borderColorSelected :
                      root.hovered ? root.borderColorHovered :
                      root.borderColor

        border.width: ThemeManager.borderWidthPx

        Behavior on color { ColorAnimation { duration: root.transitionTime } }
        Behavior on border.color { ColorAnimation { duration: root.transitionTime } }
    }

    contentItem : Item
    {
        SvgIcon
        {
            id: icon
            x: root.collapsed ? (parent.width - width) / 2 : ThemeManager.contentSpacingPx * 2
            anchors.verticalCenter: parent.verticalCenter

            visible: root.iconSource !== ""
            source: root.iconSource
            color: !root.enabled ? root.contentColorDisabled :
                   root.checked ? root.contentColorSelected :
                   root.hovered ? root.contentColorHovered :
                   root.contentColor

            Behavior on x
            {
                NumberAnimation
                {
                    duration: ThemeManager.transitionTime
                    easing.type: Easing.InOutQuad
                }
            }

            Behavior on color { ColorAnimation { duration: root.transitionTime } }
        }

        Text
        {
            id: buttonText

            anchors.left: icon.right
            anchors.leftMargin: ThemeManager.contentSpacingPx * 2
            anchors.verticalCenter: parent.verticalCenter

            visible: root.text.length !== 0 && opacity > 0

            text: root.text

            font.family: ThemeManager.font
            font.weight: Font.DemiBold
            font.pixelSize: 13

            color: !root.enabled ? root.contentColorDisabled :
                   root.checked ? root.contentColorSelected :
                   root.hovered ? root.contentColorHovered :
                   root.contentColor

            opacity : root.collapsed ? 0 : 1

            Behavior on opacity { NumberAnimation { duration: root.transitionTime } }
            Behavior on color { ColorAnimation { duration: root.transitionTime } }
        }
    }

    indicator: Rectangle
    {
        id: indicatorBar

        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: ThemeManager.contentSpacingPx
        anchors.topMargin: ThemeManager.contentSpacingPx
        anchors.bottomMargin: ThemeManager.contentSpacingPx

        implicitWidth: 3
        radius: 2
        color: ThemeManager.primary0

        visible: root.checked
        opacity: root.checked ? 1.0 : 0.0

        Behavior on opacity { NumberAnimation { duration: root.transitionTime } }
    }

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias borderWidth: buttonBackground.border.width
    property alias radius: buttonBackground.radius

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int transitionTime: 100
    property bool collapsed: false

    property color backgroundColor: ThemeManager.surface1
    property color backgroundColorHovered: ThemeManager.surface2
    property color backgroundColorSelected: ThemeManager.surface2
    property color backgroundColorDisabled: backgroundColor

    property color contentColor: ThemeManager.contrastDull
    property color contentColorHovered: ThemeManager.contrast
    property color contentColorSelected: ThemeManager.contrast
    property color contentColorDisabled: contentColor

    property color borderColor: ThemeManager.surface1
    property color borderColorHovered: ThemeManager.surface3
    property color borderColorSelected: ThemeManager.surface3
    property color borderColorDisabled: borderColor

    property string iconSource: ""
}
