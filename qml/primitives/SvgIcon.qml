//---------------------------------------------------------------------------
// Filename: SvgIcon.qml
// Author: Charles Bassani
// Description: Renders SVG icons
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
    // Properties
    //-----------------------------------------------------------------------
    property int size: 18
    property string source: ""
    property color color: ThemeManager.contrast
    readonly property int _sourceSide: Math.max(1, Math.ceil(root.size * (Screen.devicePixelRatio || 1)))

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitWidth: root.size
    implicitHeight: root.size
    visible: root.source !== ""

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on rotation { StyledNumberAnimation {} }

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
        sourceSize: Qt.size(root._sourceSide, root._sourceSide)
        visible: false
    }

    MultiEffect
    {
        anchors.centerIn: parent
        width: root.size
        height: root.size
        source: icon

        opacity: root.color.a

        colorization: 1.0
        colorizationColor: root.color

        Behavior on colorizationColor { StyledColorAnimation {} }
        Behavior on opacity { StyledNumberAnimation {} }
    }
}