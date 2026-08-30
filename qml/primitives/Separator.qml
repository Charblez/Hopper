//---------------------------------------------------------------------------
// Filename: Separator.qml
// Author: Charles Bassani
// Description: 2 px bar for separating fields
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
Rectangle
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    Layout.fillWidth: true
    implicitHeight: 2
    height: 2
    color: ThemeManager.surface3
}
