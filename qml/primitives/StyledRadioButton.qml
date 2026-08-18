//---------------------------------------------------------------------------
// Filename: StyledRadioButton.qml
// Author: Charles Bassani
// Description: Styled radio button component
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
    indicator: null

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    background: Rectangle
    {
        id: buttonBackground
        radius: ThemeManager.innerRadiusPx
        color: !root.enabled ? root.backgroundColorDisabled :
               root.checked ? root.backgroundColorSelected :
               root.hovered ? root.backgroundColorHovered :
               root.backgroundColor

        border.color: !root.enabled ? root.borderColorDisabled :
                      root.checked ? root.borderColorSelected :
                      root.hovered ? root.borderColorHovered :
                      root.borderColor

        border.width: ThemeManager.borderWidthPx

        Behavior on color { StyledColorAnimation {} }
        Behavior on border.color { StyledColorAnimation {} }
    }

    contentItem : Item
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
                       root.checked ? root.contentColorSelected :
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
                       root.checked ? root.contentColorSelected :
                       root.hovered ? root.contentColorHovered :
                       root.contentColor

                Behavior on color { StyledColorAnimation {} }
            }
        }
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

    property color backgroundColor: ThemeManager.surface2
    property color backgroundColorHovered: backgroundColor
    property color backgroundColorSelected: ThemeManager.primaryFill
    property color backgroundColorDisabled: backgroundColor

    property color contentColor: ThemeManager.contrastDull
    property color contentColorHovered: ThemeManager.contrast
    property color contentColorSelected: ThemeManager.contrast
    property color contentColorDisabled: contentColor

    property color borderColor: ThemeManager.surface3
    property color borderColorHovered: ThemeManager.primary0
    property color borderColorSelected: ThemeManager.primary0
    property color borderColorDisabled: borderColor

    property string iconSource: ""
}
