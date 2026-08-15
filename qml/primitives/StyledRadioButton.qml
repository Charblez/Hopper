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

        border.width: 0

        Behavior on color { ColorAnimation { duration: root.transitionTime } }
        Behavior on border.color { ColorAnimation { duration: root.transitionTime } }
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

                Behavior on color { ColorAnimation { duration: root.transitionTime } }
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

                Behavior on color { ColorAnimation { duration: root.transitionTime } }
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

    property color backgroundColor: ThemeManager.primary0
    property color backgroundColorHovered: backgroundColor
    property color backgroundColorSelected: backgroundColor
    property color backgroundColorDisabled: backgroundColor

    property color contentColor: ThemeManager.contrast
    property color contentColorHovered: contentColor
    property color contentColorSelected: contentColor
    property color contentColorDisabled: contentColor

    property color borderColor: ThemeManager.surface1
    property color borderColorHovered: borderColor
    property color borderColorSelected: borderColor
    property color borderColorDisabled: borderColor

    property string iconSource: ""
}
