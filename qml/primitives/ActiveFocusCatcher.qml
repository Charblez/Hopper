//---------------------------------------------------------------------------
// Filename: ActiveFocusCatcher.qml
// Author: Charles Bassani
// Description: Catches mouse clicks outside of areas to defocus fields
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
MouseArea
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    anchors.fill: parent
    propagateComposedEvents: true
    focus: true
    onClicked: { forceActiveFocus() }
    z: -1
}
