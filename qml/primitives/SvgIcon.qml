//---------------------------------------------------------------------------
// Filename: SvgIcon.qml
// Author: Charles Bassani
// Description: Renders SVG icons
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
Item
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Image
    {
        id: icon
        anchors.centerIn: parent
        width: root.size
        height: root.size
        source: root.source
        visible: false
    }

    MultiEffect
    {
        anchors.centerIn: parent
        width: root.size
        height: root.size
        source: icon

        colorization: 1.0
        colorizationColor: root.color

        Behavior on colorizationColor { ColorAnimation { duration: root.transitionTime } }
    }

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int size: 16
    property url source
    property color color: ThemeManager.contrast
    property int transitionTime: ThemeManager.transitionTime
}