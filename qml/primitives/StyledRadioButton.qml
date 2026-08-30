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

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias borderWidth: buttonBackground.border.width
    property alias radius: buttonBackground.radius
    property alias iconSize: icon.size
    property alias iconSource: icon.source
    property alias iconRotation: icon.rotation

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

    contentItem: Item /* Icon & Text Container */
    {
        implicitWidth: buttonContent.implicitWidth
        implicitHeight: buttonContent.implicitHeight

        StyledRowLayout
        {
            id: buttonContent
            anchors.centerIn: parent

            SvgIcon /* Button Icon */
            {
                id: icon
                color: !root.enabled ? root.contentColorDisabled :
                       root.checked ? root.contentColorSelected :
                       root.hovered ? root.contentColorHovered :
                       root.contentColor
            }

            StyledText /* Button Text */
            {
                id: buttonText
                text: root.text

                color: !root.enabled ? root.contentColorDisabled :
                       root.checked ? root.contentColorSelected :
                       root.hovered ? root.contentColorHovered :
                       root.contentColor
            }
        }
    }
}
