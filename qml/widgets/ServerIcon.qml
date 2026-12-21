//---------------------------------------------------------------------------
// Filename: ServerIcon.qml
// Author: Charles Bassani
// Description: Server icon with rounded corners, or initials without one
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
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------

    //-------------------------------------------------------------------
    // Server Initials Background
    //-------------------------------------------------------------------
    Rectangle
    {
        visible: root.source === ""
        anchors.fill: parent

        radius: root.radius
        bottomLeftRadius: root.bottomLeftRadius ? root.bottomLeftRadius : root.radius
        bottomRightRadius: root.bottomRightRadius ? root.bottomRightRadius : root.radius
        topLeftRadius: root.topLeftRadius ? root.topLeftRadius : root.radius
        topRightRadius: root.topRightRadius ? root.topRightRadius : root.radius

        border.width: root.borderWidth
        border.color: ThemeManager.surface3
        color: ThemeManager.surface2

        //-------------------------------------------------------------------
        // Server Initials
        //-------------------------------------------------------------------
        StyledText
        {
            id: nameText
            anchors.centerIn: parent
            //Scales with the icon
            font.family: ThemeManager.font
            font.weight: Font.DemiBold
            font.pixelSize: Math.max(10, Math.round(root.height * 0.28))

            text:
            {
                if(root.source !== "") return ""
                if(root.serverName && root.serverName.trim().length > 0)
                {
                    var names = root.serverName.trim().split(/\s+/)
                    var ret = names[0][0]
                    if(names.length > 1 && names[1].length > 0) ret += names[1][0]
                    return ret.toUpperCase()
                }
                else return "H"
            }
        }
    }

    //-------------------------------------------------------------------
    // Server Icon Renderer
    //-------------------------------------------------------------------
    Item
    {
        id: imageSource
        anchors.fill: parent

        // Apply the effect to the live layer so icons created inside a clipped
        // view during startup are rendered before their texture is sampled.
        layer.enabled: true
        layer.effect: MultiEffect
        {
            blurEnabled: true
            blurMax: 32
            blur: root._currentBlur

            maskEnabled: true
            maskSource: mask
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0

            autoPaddingEnabled: false
        }

        //-------------------------------------------------------------------
        // Server Icon
        //-------------------------------------------------------------------
        Image
        {
            id: image
            anchors.fill: parent
            source: root.source
            fillMode: Image.PreserveAspectCrop

            scale: root.zoom ? root.zoomAmount : 1.0
            Behavior on scale
            {
                NumberAnimation
                {
                    duration: root.transitionTime
                    easing.type: Easing.OutCubic
                }
            }
        }
    }

    //-------------------------------------------------------------------
    // Server Icon Rendering Mask
    //-------------------------------------------------------------------
    Rectangle
    {
        id: mask

        anchors.fill: parent

        radius: root.radius
        bottomLeftRadius: root.bottomLeftRadius ? root.bottomLeftRadius : root.radius
        bottomRightRadius: root.bottomRightRadius ? root.bottomRightRadius : root.radius
        topLeftRadius: root.topLeftRadius ? root.topLeftRadius : root.radius
        topRightRadius: root.topRightRadius ? root.topRightRadius : root.radius

        visible: false
        layer.enabled: true
        layer.smooth: true
    }

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on _currentBlur { StyledNumberAnimation {} }

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias text: nameText.text
    property alias textColor: nameText.color

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int radius: ThemeManager.innerRadiusPx
    property int bottomLeftRadius: 0
    property int bottomRightRadius: 0
    property int topLeftRadius: 0
    property int topRightRadius: 0

    property int borderWidth: ThemeManager.borderWidthPx

    property int transitionTime: ThemeManager.transitionTime

    property bool zoom: false
    property real zoomAmount: 1.2
    property bool blur: false
    property real blurAmount: 0.5

    property string source: ""
    property string serverName: ""

    property real _currentBlur: blur ? blurAmount : 0.0
}
