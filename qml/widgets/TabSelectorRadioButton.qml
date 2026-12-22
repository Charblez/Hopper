//---------------------------------------------------------------------------
// Filename: TabSelectorRadioButton.qml
// Author: Charles Bassani
// Description: Radio button for switching between tabs
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic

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
    background: Item
    {
        Rectangle /* Accent bar, the only mark on the selected tab */
        {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: ThemeManager.contentSpacingPx
            anchors.rightMargin: ThemeManager.contentSpacingPx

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
            font: ThemeManager.bodyFont
            color: !root.enabled ? root.contentColorDisabled :
                   root.checked ? root.contentColorSelected :
                   root.hovered ? root.contentColorHovered :
                   root.contentColor

            Behavior on opacity { StyledNumberAnimation {} }
            Behavior on color { StyledColorAnimation {} }
        }
    }

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int transitionTime: 100

    property color contentColor: ThemeManager.contrastDull
    property color contentColorHovered: ThemeManager.contrast
    property color contentColorSelected: ThemeManager.contrast
    property color contentColorDisabled: contentColor

    property string iconSource: ""
    property int iconSize: 18
}
