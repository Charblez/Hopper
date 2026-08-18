//---------------------------------------------------------------------------
// Filename: .qml
// Author: Charles Bassani
// Description:
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects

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
        visible: root.url === "" || root.url === null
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
        Text
        {
            id: nameText
            anchors.centerIn: parent
            color: ThemeManager.contrast
            font.family: ThemeManager.font
            font.weight: Font.DemiBold

            text:
            {
                if(root.url !== "") return ""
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

        layer.enabled: true
        visible: false

        //-------------------------------------------------------------------
        // Server Icon
        //-------------------------------------------------------------------
        Image
        {
            id: image
            anchors.fill: parent
            source: root.url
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
    // Server Icon Effect Renderer
    //-------------------------------------------------------------------
    MultiEffect
    {
        source: imageSource
        anchors.fill: parent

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
    Behavior on _currentBlur
    {
        NumberAnimation
        {
            duration: root.transitionTime
            easing.type: Easing.OutCubic
        }
    }

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias text: nameText.text
    property alias textColor: nameText.color
    property alias font: nameText.font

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
    property bool dim: false

    property string url: ""
    property string serverName: ""

    property real _currentBlur: blur ? blurAmount : 0.0
}
