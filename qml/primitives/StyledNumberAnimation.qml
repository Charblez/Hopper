//---------------------------------------------------------------------------
// Filename: StyledNumberAnimation.qml
// Author: Charles Bassani
// Description: Styled number animation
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
NumberAnimation
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    duration: ThemeManager.transitionTime
    easing.type: Easing.OutCubic
}
