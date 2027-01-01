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
        visible: root._hasImage

        // Apply the effect to the live layer so icons created inside a clipped
        // view during startup are rendered before their texture is sampled.
        // Blur stays off unless actively blurring so Qt skips blur mipmaps.
        layer.enabled: root._needsLayer
        layer.effect: MultiEffect
        {
            blurEnabled: root._useBlur
            blurMax: 32
            blur: root._useBlur ? root._currentBlur : 0.0

            maskEnabled: root._hasRadius
            maskSource: root._hasRadius ? mask : null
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
            sourceSize: root._hasImage ? Qt.size(root._sourceSide, root._sourceSide) : Qt.size(0, 0)
            asynchronous: root.asyncLoading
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
        bottomLeftRadius: root._blRadius
        bottomRightRadius: root._brRadius
        topLeftRadius: root._tlRadius
        topRightRadius: root._trRadius

        visible: false
        layer.enabled: root._hasImage && root._hasRadius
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
    property bool blurEnabled: true
    property bool blur: false
    property real blurAmount: 0.5

    property string source: ""
    property string serverName: ""
    property bool asyncLoading: true
    property int fixedSourceSize: 0

    property real _currentBlur: (blurEnabled && blur) ? blurAmount : 0.0

    readonly property bool _hasImage: root.source !== ""
    readonly property int _tlRadius: root.topLeftRadius ? root.topLeftRadius : root.radius
    readonly property int _trRadius: root.topRightRadius ? root.topRightRadius : root.radius
    readonly property int _blRadius: root.bottomLeftRadius ? root.bottomLeftRadius : root.radius
    readonly property int _brRadius: root.bottomRightRadius ? root.bottomRightRadius : root.radius
    readonly property bool _hasRadius: _tlRadius > 0 || _trRadius > 0 || _blRadius > 0 || _brRadius > 0
    readonly property bool _useBlur: _hasImage && root.blurEnabled && (root.blur || root._currentBlur > 0)
    readonly property bool _needsLayer: _hasImage && (_useBlur || _hasRadius)
    readonly property real _logicalSize: Math.max(root.width, root.height, root.implicitWidth, root.implicitHeight)
    readonly property int _rawSourceSide: Math.ceil((_logicalSize > 0 ? _logicalSize : 64) * (Screen.devicePixelRatio || 1))
    readonly property int _sourceSide: root.fixedSourceSize > 0
                                       ? root.fixedSourceSize
                                       : Math.min(256, Math.max(32, Math.ceil(_rawSourceSide / 32) * 32))
}
