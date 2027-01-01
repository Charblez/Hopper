//---------------------------------------------------------------------------
// Filename: ServerIconTransition.qml
// Author: Charles Bassani
// Description: Shared-element overlay that moves and scales a clicked server
//              icon into the server dashboard header without texture churn
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property Item targetContainer: null
    property int duration: ThemeManager.transitionTime * 2
    readonly property bool active: _active

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool _active: false
    property Server _server: null
    property Item _targetPage: null
    property Item _targetIcon: null
    property real _progress: 0.0

    property real _startX: 0
    property real _startY: 0
    property real _startWidth: 0
    property real _startHeight: 0
    property real _startTopLeftRadius: 0
    property real _startTopRightRadius: 0
    property real _startBottomLeftRadius: 0
    property real _startBottomRightRadius: 0
    property real _startBorderWidth: 0
    property int _fixedSourceSize: 128

    property real _targetX: 0
    property real _targetY: 0
    property real _targetWidth: 104
    property real _targetHeight: 104
    property real _targetRadius: ThemeManager.innerRadiusPx
    property real _targetBorderWidth: 2

    //Keep the flying icon's logical size constant and animate GPU Scale so
    //Qt never reallocates the MultiEffect/mask FBOs or reloads sourceSize.
    readonly property real _baseWidth: Math.max(1, _startWidth, _targetWidth)
    readonly property real _baseHeight: Math.max(1, _startHeight, _targetHeight)
    readonly property real _currentWidth: Math.max(1, _lerp(_startWidth, _targetWidth))
    readonly property real _currentHeight: Math.max(1, _lerp(_startHeight, _targetHeight))
    readonly property real _scaleX: _currentWidth / _baseWidth
    readonly property real _scaleY: _currentHeight / _baseHeight
    readonly property real _radiusScale: Math.max(0.01, Math.min(_scaleX, _scaleY))

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _lerp(fromValue, toValue)
    {
        return fromValue + (toValue - fromValue) * _progress
    }

    function _cornerRadius(sourceIcon, cornerValue)
    {
        return cornerValue > 0 ? cornerValue : sourceIcon.radius
    }

    function _bucketSize(logicalSide)
    {
        const raw = Math.ceil(Math.max(32, logicalSide) * (Screen.devicePixelRatio || 1))
        return Math.min(256, Math.max(32, Math.ceil(raw / 32) * 32))
    }

    function capture(serverData, sourceIcon)
    {
        cancel()
        if(!serverData || !sourceIcon || sourceIcon.width <= 0 || sourceIcon.height <= 0)
            return false

        const origin = sourceIcon.mapToItem(root, 0, 0)
        _startX = origin.x
        _startY = origin.y
        _startWidth = sourceIcon.width
        _startHeight = sourceIcon.height
        _startTopLeftRadius = _cornerRadius(sourceIcon, sourceIcon.topLeftRadius)
        _startTopRightRadius = _cornerRadius(sourceIcon, sourceIcon.topRightRadius)
        _startBottomLeftRadius = _cornerRadius(sourceIcon, sourceIcon.bottomLeftRadius)
        _startBottomRightRadius = _cornerRadius(sourceIcon, sourceIcon.bottomRightRadius)
        _startBorderWidth = sourceIcon.borderWidth
        const sourcePixels = sourceIcon._sourceSide !== undefined && sourceIcon._sourceSide > 0
                             ? sourceIcon._sourceSide
                             : _bucketSize(Math.max(_startWidth, _startHeight))
        _fixedSourceSize = Math.max(sourcePixels, _bucketSize(104))
        _server = serverData
        return true
    }

    function launch(targetPage)
    {
        if(!_server || !targetPage)
        {
            cancel()
            return
        }

        _targetPage = targetPage
        _targetIcon = targetPage.headerIcon ?? null

        // Seed with the dashboard header's known slot so frame 0 starts right away
        if(targetContainer)
        {
            _targetX = targetContainer.x + ThemeManager.contentSpacingPx + 16
            _targetY = targetContainer.y + ThemeManager.contentSpacingPx + 16
        }
        _targetWidth = 104
        _targetHeight = 104
        _targetRadius = ThemeManager.innerRadiusPx
        _targetBorderWidth = 2

        _progress = 0.0
        _active = true
        Qt.callLater(syncTarget)
        _anim.restart()
    }

    function syncTarget()
    {
        if(!_active || !_targetPage) return
        const targetIcon = _targetPage.headerIcon
        if(!targetIcon || targetIcon.width <= 0 || targetIcon.height <= 0) return

        //Wait until layout positions the header icon inside targetContainer
        const dest = targetIcon.mapToItem(root, 0, 0)
        if(targetContainer && dest.x <= targetContainer.x && dest.y <= targetContainer.y) return

        _targetIcon = targetIcon
        _targetX = dest.x
        _targetY = dest.y
        _targetWidth = targetIcon.width
        _targetHeight = targetIcon.height
        _targetRadius = targetIcon.radius
        _targetBorderWidth = targetIcon.borderWidth
    }

    function cancel()
    {
        _anim.stop()
        if(_targetPage) _targetPage.headerIconHidden = false
        _active = false
        _targetPage = null
        _targetIcon = null
        _server = null
        _progress = 0.0
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    z: 900
    visible: _active

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: root.targetContainer
        enabled: root._active

        function onXChanged() { root.syncTarget() }
        function onYChanged() { root.syncTarget() }
        function onWidthChanged() { root.syncTarget() }
        function onHeightChanged() { root.syncTarget() }
    }

    Connections
    {
        target: root._targetIcon
        enabled: root._active

        function onXChanged() { root.syncTarget() }
        function onYChanged() { root.syncTarget() }
        function onWidthChanged() { root.syncTarget() }
        function onHeightChanged() { root.syncTarget() }
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    NumberAnimation
    {
        id: _anim
        target: root
        property: "_progress"
        from: 0.0
        to: 1.0
        duration: root.duration
        easing.type: Easing.OutCubic

        onFinished:
        {
            if(root._targetPage) root._targetPage.headerIconHidden = false
            root._active = false
            root._targetPage = null
            root._targetIcon = null
            root._server = null
        }
    }

    ServerIcon
    {
        id: flyingIcon
        x: root._lerp(root._startX, root._targetX)
        y: root._lerp(root._startY, root._targetY)
        width: root._baseWidth
        height: root._baseHeight
        transform: Scale
        {
            xScale: root._scaleX
            yScale: root._scaleY
        }

        asyncLoading: false
        fixedSourceSize: root._fixedSourceSize
        blurEnabled: false

        radius: 0
        topLeftRadius: Math.round(root._lerp(root._startTopLeftRadius, root._targetRadius) / root._radiusScale)
        topRightRadius: Math.round(root._lerp(root._startTopRightRadius, root._targetRadius) / root._radiusScale)
        bottomLeftRadius: Math.round(root._lerp(root._startBottomLeftRadius, root._targetRadius) / root._radiusScale)
        bottomRightRadius: Math.round(root._lerp(root._startBottomRightRadius, root._targetRadius) / root._radiusScale)
        borderWidth: Math.max(1, Math.round(root._lerp(root._startBorderWidth, root._targetBorderWidth) / root._radiusScale))

        source: root._server?.iconPath ?? ""
        serverName: root._server?.name ?? ""
    }
}
