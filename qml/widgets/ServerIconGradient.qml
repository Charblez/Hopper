//---------------------------------------------------------------------------
// Filename: ServerIconGradient.qml
// Author: Charles Bassani
// Description: Ambient background wash in a server icon's colors, clipped to
//              rounded corners
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Effects

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property GameInstance instance
    property real radius: 0

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property color _primary: instance.iconPrimaryColor.valid ? instance.iconPrimaryColor
                                                                    : ThemeManager.primary0
    readonly property color _secondary: instance.iconSecondaryColor.valid ? instance.iconSecondaryColor
                                                                        : ThemeManager.primary1

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Item
    {
        anchors.fill: parent
        layer.enabled: true
        layer.effect: MultiEffect
        {
            maskEnabled: true
            maskSource: cornerMask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
            autoPaddingEnabled: false
        }

        Rectangle /* Horizontal ambient wash from extracted icon colors */
        {
            anchors.fill: parent
            gradient: Gradient
            {
                orientation: Gradient.Horizontal
                GradientStop
                {
                    position: 0.0
                    color: Qt.rgba(root._primary.r, root._primary.g, root._primary.b, 0.24)
                }
                GradientStop
                {
                    position: 0.45
                    color: Qt.rgba(root._primary.r, root._primary.g, root._primary.b, 0.11)
                }
                GradientStop
                {
                    position: 1.0
                    color: Qt.rgba(root._secondary.r, root._secondary.g, root._secondary.b, 0.26)
                }
            }
        }

        Rectangle /* Subtle vertical sheen for depth */
        {
            anchors.fill: parent
            gradient: Gradient
            {
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.04) }
                GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.16) }
            }
        }
    }

    Rectangle
    {
        id: cornerMask
        anchors.fill: parent
        radius: root.radius
        visible: false
        layer.enabled: true
        layer.smooth: true
    }
}
