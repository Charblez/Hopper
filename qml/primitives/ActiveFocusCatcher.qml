//---------------------------------------------------------------------------
// Filename: ActiveFocusCatcher.qml
// Author: Charles Bassani
// Description: Catches mouse clicks outside of areas to defocus fields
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
