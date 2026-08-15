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
    anchors.centerIn: parent
    dim: true
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    // height: contentItem ? contentItem.implicitHeight + topPadding + bottomPadding : 0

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

        ShaderEffectSource
        {
            id: blurTexture
            anchors.fill: parent
            sourceItem: root.blurSource
            sourceRect: root.blurSource ? Qt.rect(0, 0, root.blurSource.width, root.blurSource.height)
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
    property Item blurSource: null
    property real blurAmount: 0.5
    property int transitionTime: 200

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property real _currentBlur: 0.0
}
