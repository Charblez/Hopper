//---------------------------------------------------------------------------
// Filename: StyledColorAnimation.qml
// Author: Charles Bassani
// Description: Styled color animation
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
ColorAnimation
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    duration: ThemeManager.transitionTime
}
