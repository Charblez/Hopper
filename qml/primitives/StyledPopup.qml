//---------------------------------------------------------------------------
// Filename: StyledPopup.qml
// Author: Charles Bassani
// Description: Styled popup component
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Popup
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property real blurAmount: 1.0

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property real _currentBlur: 0.0

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    anchors.centerIn: Overlay.overlay
    dim: true
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    parent: Overlay.overlay

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on height { StyledNumberAnimation {} }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    background: ContainerRect
    {
        ActiveFocusCatcher {}
    }

    enter: Transition
    {
        ParallelAnimation
        {
            StyledNumberAnimation { property: "opacity"; from: 0.0; to: 1.0 }
            StyledNumberAnimation { property: "_currentBlur"; from: 0.0; to: root.blurAmount }
        }
    }

    exit: Transition
    {
        ParallelAnimation
        {
            StyledNumberAnimation { property: "opacity"; from: 1.0; to: 0.0 }
            StyledNumberAnimation { property: "_currentBlur"; from: root.blurAmount; to: 0.0 }
        }
    }

    Overlay.modal: Item /* Background Blur + Dim */
    {
        id: overlayItem
        anchors.fill: parent

        property Item blurSource: ApplicationWindow.window ? ApplicationWindow.window.mainContent : null

        function _scheduleBlurRefresh()
        {
            if(overlayItem.visible && blurTexture.sourceItem)
                Qt.callLater(function() { if(overlayItem.visible && blurTexture.sourceItem) blurTexture.scheduleUpdate() })
        }

        Component.onCompleted: _scheduleBlurRefresh()
        onVisibleChanged: _scheduleBlurRefresh()
        onWidthChanged: _scheduleBlurRefresh()
        onHeightChanged: _scheduleBlurRefresh()
        onBlurSourceChanged: _scheduleBlurRefresh()

        Connections
        {
            target: root
            function onAboutToShow() { overlayItem._scheduleBlurRefresh() }
            function onOpened() { overlayItem._scheduleBlurRefresh() }
        }

        Connections
        {
            target: overlayItem.blurSource
            enabled: overlayItem.visible
            function onXChanged() { overlayItem._scheduleBlurRefresh() }
            function onYChanged() { overlayItem._scheduleBlurRefresh() }
            function onWidthChanged() { overlayItem._scheduleBlurRefresh() }
            function onHeightChanged() { overlayItem._scheduleBlurRefresh() }
        }

        ShaderEffectSource
        {
            id: blurTexture
            anchors.fill: parent
            sourceItem: root.visible ? overlayItem.blurSource : null
            sourceRect: overlayItem.blurSource ? Qt.rect(0,
                                                         0,
                                                         overlayItem.blurSource.width,
                                                         overlayItem.blurSource.height)
                                               : Qt.rect(0, 0, 0, 0)
            live: false
            visible: false
        }

        MultiEffect
        {
            id: blurEffect
            anchors.fill: parent
            source: blurTexture
            blurEnabled: root._currentBlur > 0
            blurMax: 32
            blur: root._currentBlur
            autoPaddingEnabled: false
            brightness: -0.05
        }

        Behavior on opacity { StyledNumberAnimation {} }
    }
}
