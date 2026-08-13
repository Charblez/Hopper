//---------------------------------------------------------------------------
// Filename: StyledRadioButton.qml
// Author: Charles Bassani
// Description: Custom styling for a qml radio button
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
    font: ThemeManager.font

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

    contentItem : Text
    {
        id: buttonText
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: root.text
        visible: root.text.length !== 0
        font.family: ThemeManager.font
        font.weight: Font.DemiBold
        font.pixelSize: 13

        color: !root.enabled ? root.contentColorDisabled :
               root.checked ? root.contentColorSelected :
               root.hovered ? root.contentColorHovered :
               root.contentColor

        Behavior on color { ColorAnimation { duration: root.transitionTime } }
    }

    indicator: null

    icon.color: !root.enabled ? root.contentColorDisabled :
                root.checked ? root.contentColorSelected :
                root.hovered ? root.contentColorHovered :
                root.contentColor

    Behavior on icon.color { ColorAnimation { duration: root.transitionTime } }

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
}
