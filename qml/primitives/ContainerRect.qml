//---------------------------------------------------------------------------
// Filename: ContainerRect.qml
// Author: Charles Bassani
// Description: Styled rectangle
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
    color: ThemeManager.surface1
    border.color: ThemeManager.surface2
    border.width: ThemeManager.borderWidthPx
    radius: ThemeManager.outerRadiusPx
}
