//---------------------------------------------------------------------------
// Filename: StyledProgressBar.qml
// Author: Charles Bassani
// Description: Thin progress track; a moving piece when the amount is unknown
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
    property real value: 0    //0 to 1, or below 0 when unknown
    property alias fillColor: fill.color

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _unknown: value < 0
    property real _sweep: 0

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: 4
    radius: 2
    color: ThemeManager.surface3
    clip: true

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    NumberAnimation on _sweep
    {
        running: root._unknown && root.visible
        from: -0.3
        to: 1
        duration: 1300
        loops: Animation.Infinite
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Rectangle
    {
        id: fill
        x: root._unknown ? root.width * root._sweep : 0
        width: root.width * (root._unknown ? 0.3 : Math.min(1, root.value))
        height: parent.height
        radius: parent.radius
        color: ThemeManager.primary0

        Behavior on width { StyledNumberAnimation {} }
        Behavior on color { StyledColorAnimation {} }
    }
}
