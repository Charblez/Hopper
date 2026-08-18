//---------------------------------------------------------------------------
// Filename: FlavorRadioButton.qml
// Author: Charles Bassani
// Description: Radio button for flavors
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
StyledRadioButton
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    borderWidth: 2
    radius: ThemeManager.innerRadiusPx
    implicitHeight: ThemeManager.innerRadiusPx * 2
    implicitWidth: 80
}