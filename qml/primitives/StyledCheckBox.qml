//---------------------------------------------------------------------------
// Filename: StyledCheckBox.qml
// Author: Charles Bassani
// Description: Custom styling for a normal QML checkbox
//---------------------------------------------------------------------------
import Hopper_Rewrite 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
CheckBox
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    hoverEnabled: true
    font: ThemeManager.font

    background: Rectangle
    {
        id: checkboxBackground
        radius: ThemeManager.innerRadiusPx
        color: !root.enabled ? root.backgroundColorDisabled :
               root.checked ? root.backgroundColorChecked :
               root.hovered ? root.backgroundColorHovered :
               root.backgroundColor

        border.color: !root.enabled ? root.borderColorDisabled :
                      root.checked ? root.borderColorChecked :
                      root.hovered ? root.borderColorHovered :
                      root.borderColor

        border.width: 0

        Behavior on color { ColorAnimation { duration: root.transitionTime } }
        Behavior on border.color { ColorAnimation { duration: root.transitionTime } }
    }

    indicator: null

    icon.color: !root.enabled ? root.iconColorDisabled :
                root.checked ? root.iconColorChecked :
                root.hovered ? root.iconColorHovered :
                root.iconColor

    Behavior on icon.color { ColorAnimation { duration: root.transitionTime } }

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias borderWidth: checkboxBackground.border.width

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int transitionTime: 100

    property color backgroundColor: ThemeManager.primary0
    property color backgroundColorHovered: backgroundColor
    property color backgroundColorChecked: backgroundColor
    property color backgroundColorDisabled: backgroundColor

    property color iconColor: ThemeManager.contrast
    property color iconColorHovered: iconColor
    property color iconColorChecked: iconColor
    property color iconColorDisabled: iconColor

    property color borderColor: ThemeManager.surface1
    property color borderColorHovered: borderColor
    property color borderColorChecked: borderColor
    property color borderColorDisabled: borderColor
}
