//---------------------------------------------------------------------------
// Filename: PageSelectorRadioButton.qml
// Author: Charles Bassani
// Description: Radio button for page selectors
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
    contentItem : null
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
    }

    SvgIcon
    {
        id: icon
        anchors.left: parent.left
        anchors.leftMargin: root.collapsed ? (parent.width - width) / 2
                            : root.checked ? ThemeManager.contentSpacingPx + indicatorBar.x
                            : ThemeManager.contentSpacingPx
        anchors.verticalCenter: parent.verticalCenter

        visible: root.iconSource !== ""
        source: root.iconSource
        color: !root.enabled ? root.contentColorDisabled :
               root.checked ? root.contentColorSelected :
               root.hovered ? root.contentColorHovered :
               root.contentColor

        Behavior on anchors.leftMargin { StyledNumberAnimation {} }
        Behavior on color { ColorAnimation { duration: root.transitionTime } }
    }

    Text
    {
        anchors.left: icon.right
        anchors.leftMargin: ThemeManager.contentSpacingPx
        anchors.right: parent.right
        anchors.rightMargin: ThemeManager.contentSpacingPx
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
        elide: Text.ElideRight

        Behavior on opacity { StyledNumberAnimation {} }
        Behavior on color { StyledColorAnimation {} }
    }

    Rectangle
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

        opacity: root.checked && !root.collapsed ? 1.0 : 0.0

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
    property color borderColorSelected: collapsed ? ThemeManager.primary0 : ThemeManager.surface3
    property color borderColorDisabled: borderColor

    property string iconSource: ""
}
