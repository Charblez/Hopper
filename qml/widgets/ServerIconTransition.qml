//---------------------------------------------------------------------------
// Filename: ServerIconTransition.qml
// Author: Charles Bassani
// Description: Shared-element overlay that moves and scales a clicked server
//              icon into the server dashboard header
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

    property real _targetX: 0
    property real _targetY: 0
    property real _targetWidth: 104
    property real _targetHeight: 104
    property real _targetRadius: ThemeManager.outerRadiusPx
    property real _targetBorderWidth: 2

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

        // Seed with the dashboard header's known slot so frame 0 starts right away
        if(targetContainer)
        {
            _targetX = targetContainer.x + ThemeManager.contentSpacingPx + 16
            _targetY = targetContainer.y + ThemeManager.contentSpacingPx + 16
        }
        _targetWidth = 104
        _targetHeight = 104
        _targetRadius = ThemeManager.outerRadiusPx
        _targetBorderWidth = 2

        _progress = 0.0
        _active = true
        syncTarget()
        Qt.callLater(syncTarget)
        _anim.restart()
    }

    function syncTarget()
    {
        if(!_active || !_targetPage) return
        const targetIcon = _targetPage.headerIcon
        if(!targetIcon || targetIcon.width <= 0 || targetIcon.height <= 0) return

        const dest = targetIcon.mapToItem(root, 0, 0)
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
        easing.type: Easing.InCubic

        onFinished:
        {
            if(root._targetPage) root._targetPage.headerIconHidden = false
            root._active = false
            root._targetPage = null
            root._server = null
        }
    }

    ServerIcon
    {
        id: flyingIcon
        x: root._lerp(root._startX, root._targetX)
        y: root._lerp(root._startY, root._targetY)
        width: Math.max(1, root._lerp(root._startWidth, root._targetWidth))
        height: Math.max(1, root._lerp(root._startHeight, root._targetHeight))

        radius: 0
        topLeftRadius: Math.round(root._lerp(root._startTopLeftRadius, root._targetRadius))
        topRightRadius: Math.round(root._lerp(root._startTopRightRadius, root._targetRadius))
        bottomLeftRadius: Math.round(root._lerp(root._startBottomLeftRadius, root._targetRadius))
        bottomRightRadius: Math.round(root._lerp(root._startBottomRightRadius, root._targetRadius))
        borderWidth: Math.round(root._lerp(root._startBorderWidth, root._targetBorderWidth))

        source: root._server?.iconPath ?? ""
        serverName: root._server?.name ?? ""
    }
}
