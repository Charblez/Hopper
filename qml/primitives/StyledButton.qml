//---------------------------------------------------------------------------
// Filename: StyledButton.qml
// Author: Charles Bassani
// Description: Styled button component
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
Button
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    hoverEnabled: true
    implicitHeight: ThemeManager.fieldHeightPx
    Layout.preferredWidth: 120

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    background: Rectangle
    {
        id: buttonBackground
        radius: ThemeManager.innerRadiusPx

        color: !root.enabled ? root.backgroundColorDisabled :
               root.down ? root.backgroundColorClicked :
               root.hovered ? root.backgroundColorHovered :
               root.backgroundColor

        border.color: !root.enabled ? root.borderColorDisabled :
                      root.down ? root.borderColorClicked :
                      root.hovered ? root.borderColorHovered :
                      root.borderColor

        border.width: ThemeManager.borderWidthPx

        Behavior on color { StyledColorAnimation {} }
        Behavior on border.color { StyledColorAnimation {} }
    }

    contentItem: Item
    {
        implicitWidth: buttonContent.implicitWidth
        implicitHeight: buttonContent.implicitHeight

        RowLayout
        {
            id: buttonContent
            anchors.centerIn: parent
            spacing: ThemeManager.contentSpacingPx

            Text
            {
                id: buttonText

                visible: root.text.length !== 0

                text: root.text

                font.family: ThemeManager.font
                font.weight: Font.DemiBold
                font.pixelSize: 13

                color: !root.enabled ? root.contentColorDisabled :
                       root.down ? root.contentColorClicked :
                       root.hovered ? root.contentColorHovered :
                       root.contentColor

                Behavior on color { StyledColorAnimation {} }
            }

            SvgIcon
            {
                id: icon
                visible: root.iconSource !== ""
                source: root.iconSource
                color: !root.enabled ? root.contentColorDisabled :
                       root.down ? root.contentColorClicked :
                       root.hovered ? root.contentColorHovered :
                       root.contentColor
                size: root.iconSize
            }
        }
    }

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias borderWidth: buttonBackground.border.width
    property alias radius: buttonBackground.radius
    property alias iconRotation: icon.rotation

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int transitionTime: ThemeManager.transitionTime
    property bool secondary: false

    property color backgroundColor: secondary ? ThemeManager.surface2 : ThemeManager.primary0
    property color backgroundColorHovered: secondary ? ThemeManager.surface2 : ThemeManager.primary1
    property color backgroundColorClicked: backgroundColor
    property color backgroundColorDisabled: ThemeManager.surface2

    property color contentColor: ThemeManager.contrast
    property color contentColorHovered: ThemeManager.contrast
    property color contentColorClicked: ThemeManager.contrast
    property color contentColorDisabled: ThemeManager.contrastDull

    property color borderColor: secondary ? ThemeManager.surface3 : backgroundColor
    property color borderColorHovered: ThemeManager.primary0
    property color borderColorClicked: borderColor
    property color borderColorDisabled: backgroundColorDisabled

    property string iconSource: ""
    property int iconSize: 12
}
