//---------------------------------------------------------------------------
// Filename: PlayerHead.qml
// Author: Charles Bassani
// Description: Face of a player's skin, or an initial until it is downloaded
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Rectangle
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string playerName: ""
    property url skin: ""

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitWidth: 40
    implicitHeight: 40
    radius: ThemeManager.innerRadiusPx / 2
    color: ThemeManager.surface2

    //-----------------------------------------------------------------------
    // Reusable Skin Layer Component
    //-----------------------------------------------------------------------
    component Layer: Image
    {
        anchors.fill: parent
        source: root.skin
        smooth: false
        asynchronous: true
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledText /* Initial */
    {
        anchors.centerIn: parent
        visible: face.status !== Image.Ready
        text: root.playerName.replace(/[^A-Za-z0-9]/g, "").charAt(0).toUpperCase()
        font: ThemeManager.subheadingFont
        color: ThemeManager.contrastDull
    }

    Layer
    {
        id: face
        sourceClipRect: Qt.rect(8, 8, 8, 8)
    }

    Layer /* Hat */
    {
        sourceClipRect: Qt.rect(40, 8, 8, 8)
    }
}
