//---------------------------------------------------------------------------
// Filename: TabSelectorRadioButton.qml
// Author: Charles Bassani
// Description: Radio button for switching between tabs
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
    indicator: null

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

        Behavior on color { StyledColorAnimation {} }
        Behavior on border.color { StyledColorAnimation {} }

        Rectangle
        {
            id: indicatorBar

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: ThemeManager.contentSpacingPx
            anchors.rightMargin: ThemeManager.contentSpacingPx
            anchors.bottomMargin: 0

            opacity: root.checked ? 1.0 : 0.0
            implicitHeight: 3
            radius: 2
            color: ThemeManager.primary0

            Behavior on opacity { NumberAnimation { duration: root.transitionTime } }
        }
    }

    contentItem: StyledRowLayout
    {
        SvgIcon
        {
            id: icon

            size: root.iconSize
            visible: root.iconSource !== ""
            source: root.iconSource
            color: !root.enabled ? root.contentColorDisabled :
                   root.checked ? root.contentColorSelected :
                   root.hovered ? root.contentColorHovered :
                   root.contentColor

            Behavior on color { ColorAnimation { duration: root.transitionTime } }
        }

        StyledText
        {
            id: tabText

            visible: root.text.length !== 0 && opacity > 0
            text: root.text
            font.pixelSize: 13
            color: !root.enabled ? root.contentColorDisabled :
                   root.checked ? root.contentColorSelected :
                   root.hovered ? root.contentColorHovered :
                   root.contentColor

            Behavior on opacity { StyledNumberAnimation {} }
            Behavior on color { StyledColorAnimation {} }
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
    property int iconSize: 18
}
