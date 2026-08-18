//---------------------------------------------------------------------------
// Filename: StyledText.qml
// Author: Charles Bassani
// Description: Styled text component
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
Text
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    font.family: ThemeManager.font
    font.weight: Font.DemiBold
    color: ThemeManager.contrast

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on color { StyledColorAnimation {} }

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int transitionTime: ThemeManager.transitionTime
}
