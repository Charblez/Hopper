//---------------------------------------------------------------------------
// Filename: IconButton.qml
// Author: Charles Bassani
// Description: Transparent icon-only button with a tooltip, an optional
//              active (toggled) look and an optional spinning icon
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Button
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string iconSource: ""
    property int iconSize: 16
    property real iconRotation: 0
    property string toolTipText: ""

    //Toggled look, for filter chips and similar switches
    property bool active: false

    //Spins the icon, e.g. while a refresh is running
    property bool spinning: false

    property color iconColor: ThemeManager.contrastDull
    property color iconColorHovered: ThemeManager.contrast
    property color iconColorActive: ThemeManager.primary1

    property color backgroundColorHovered: ThemeManager.surface2
    property color backgroundColorActive: ThemeManager.primaryFill
    property color borderColorActive: ThemeManager.primary0

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias radius: buttonBackground.radius

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitWidth: 32
    implicitHeight: 32
    padding: 0
    hoverEnabled: true
    focusPolicy: Qt.NoFocus
    opacity: enabled ? 1.0 : 0.4

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on opacity { StyledNumberAnimation {} }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    background: Rectangle
    {
        id: buttonBackground
        radius: ThemeManager.innerRadiusPx
        color: root.active ? root.backgroundColorActive
             : root.enabled && (root.hovered || root.down) ? root.backgroundColorHovered
             : "transparent"
        border.width: root.active ? ThemeManager.borderWidthPx : 0
        border.color: root.borderColorActive

        Behavior on color { StyledColorAnimation {} }
    }

    contentItem: Item
    {
        implicitWidth: root.iconSize
        implicitHeight: root.iconSize

        Item /* Rotation */
        {
            anchors.centerIn: parent
            width: root.iconSize
            height: root.iconSize
            rotation: root.iconRotation

            Item /* Spin */
            {
                anchors.fill: parent

                SvgIcon
                {
                    anchors.centerIn: parent
                    size: root.iconSize
                    source: root.iconSource
                    color: root.active ? root.iconColorActive
                         : root.enabled && root.hovered ? root.iconColorHovered
                         : root.iconColor
                }

                RotationAnimation on rotation
                {
                    running: root.spinning
                    alwaysRunToEnd: true
                    from: 0
                    to: 360
                    duration: 1100
                    loops: Animation.Infinite
                }
            }
        }
    }

    StyledToolTip
    {
        visible: root.hovered && root.toolTipText.length > 0
        text: root.toolTipText
    }
}
