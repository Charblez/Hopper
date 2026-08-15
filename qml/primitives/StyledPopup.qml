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
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Popup
{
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
    // Component Setup
    //-----------------------------------------------------------------------
    background: Rectangle
    {
        ActiveFocusCatcher {}

        color: ThemeManager.surface1
        radius: ThemeManager.outerRadiusPx
        border.color: ThemeManager.surface2
        border.width: ThemeManager.borderWidthPx
    }

    enter: Transition
    {
        ParallelAnimation
        {
            NumberAnimation
            {
                property: "opacity"
                from: 0.0
                to: 1.0
                duration: root.transitionTime
                easing.type: Easing.OutCubic
            }

            NumberAnimation
            {
                property: "_currentBlur"
                from: 0.0
                to: root.blurAmount
                duration: root.transitionTime
                easing.type: Easing.OutCubic
            }
        }
    }

    exit: Transition
    {
        ParallelAnimation
        {
            NumberAnimation
            {
                property: "opacity"
                from: 1.0
                to: 0.0
                duration: root.transitionTime
                easing.type: Easing.OutCubic
            }

            NumberAnimation
            {
                property: "_currentBlur"
                from: root.blurAmount
                to: 0.0
                duration: root.transitionTime
                easing.type: Easing.OutCubic
            }
        }
    }

    Overlay.modal: Item
    {
        id: overlayItem
        anchors.fill: parent

        property Item blurSource: ApplicationWindow.window ? ApplicationWindow.window.mainContent: null

        ShaderEffectSource
        {
            id: blurTexture
            anchors.fill: parent
            sourceItem: overlayItem.blurSource
            sourceRect: overlayItem.blurSource ? Qt.rect(0,
                                                         0,
                                                         overlayItem.blurSource.width,
                                                         overlayItem.blurSource.height)
                                        : Qt.rect(0, 0, 0, 0)
            live: true
            visible: false
        }

        MultiEffect
        {
            id: blurEffect
            anchors.fill: parent
            source: blurTexture
            blurEnabled: true
            blurMax: 32
            blur: root._currentBlur
            autoPaddingEnabled: false
            brightness: -0.05
        }

        Behavior on opacity
        {
            NumberAnimation
            {
                duration: root.transitionTime
                easing.type: Easing.OutCubic
            }
        }
    }
    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on height { NumberAnimation { duration: ThemeManager.transitionTime } }

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property real blurAmount: 1.0
    property int transitionTime: 200

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property real _currentBlur: 0.0
}
