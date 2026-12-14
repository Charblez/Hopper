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
    // Properties
    //-----------------------------------------------------------------------
    property int transitionTime: ThemeManager.transitionTime
    property bool secondary: false

    property color backgroundColor: secondary ? ThemeManager.surface2 : ThemeManager.primary0
    property color backgroundColorHovered: secondary ? ThemeManager.surface3 : ThemeManager.primary1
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
    implicitHeight: ThemeManager.fieldHeightPx
    implicitWidth: 120

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    background: Rectangle /* Background */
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
                       root.down ? root.contentColorClicked :
                       root.hovered ? root.contentColorHovered :
                       root.contentColor
            }

            StyledText /* Button Text */
            {
                id: buttonText
                visible: root.text.length !== 0
                text: root.text

                color: !root.enabled ? root.contentColorDisabled :
                       root.down ? root.contentColorClicked :
                       root.hovered ? root.contentColorHovered :
                       root.contentColor

                Behavior on color { StyledColorAnimation {} }
            }
        }
    }
}
