//---------------------------------------------------------------------------
// Filename: StyledCheckBox.qml
// Author: Charles Bassani
// Description: Styled checkbox component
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
CheckBox
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    hoverEnabled: true
    font: ThemeManager.font
    implicitWidth: ThemeManager.innerRadiusPx * 2
    implicitHeight: implicitWidth

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    background: Rectangle
    {
        id: checkboxBackground
        radius: ThemeManager.innerRadiusPx

        color: !root.enabled ? root.backgroundColorDisabled :
               root.hovered ? root.backgroundColorHovered :
               root.checked ? root.backgroundColorChecked :
               root.backgroundColor

        border.color: !root.enabled ? root.borderColorDisabled :
                      root.hovered ? root.borderColorHovered :
                      root.checked ? root.borderColorChecked :
                      root.borderColor

        border.width: ThemeManager.borderWidthPx

        Behavior on color { StyledColorAnimation {} }
        Behavior on border.color { StyledColorAnimation {} }
    }

    indicator: SvgIcon
    {
        id: icon
        anchors.centerIn: parent
        color: !root.enabled ? root.iconColorDisabled
               : root.hovered ? root.iconColorHovered
               : root.checked ? root.iconColorChecked
               : root.iconColor
        source: "../../rsc/icons/check.svg"
        rotation: 0
    }

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias borderWidth: checkboxBackground.border.width
    property alias radius: checkboxBackground.radius
    property alias iconSize: icon.size
    property alias iconSource: icon.source
    property alias iconRotation: icon.rotation

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int transitionTime: ThemeManager.transitionTime

    property color backgroundColor: ThemeManager.surface2
    property color backgroundColorHovered: backgroundColor
    property color backgroundColorChecked: ThemeManager.primaryFill
    property color backgroundColorDisabled: backgroundColor

    property color iconColor: ThemeManager.contrastDull
    property color iconColorHovered: ThemeManager.contrast
    property color iconColorChecked: iconColorHovered
    property color iconColorDisabled: iconColor

    property color borderColor: ThemeManager.surface3
    property color borderColorHovered: ThemeManager.primary0
    property color borderColorChecked: ThemeManager.primary0
    property color borderColorDisabled: backgroundColor
}
