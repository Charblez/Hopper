//---------------------------------------------------------------------------
// Filename: PageSelectorRadioButton.qml
// Author: Charles Bassani
// Description: Radio button for page selectors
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
StyledButton
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: ThemeManager.fieldHeightPx
    radius: ThemeManager.innerRadiusPx
    Layout.fillWidth: true

    backgroundColor: ThemeManager.surface1
    backgroundColorHovered: ThemeManager.surface2
    backgroundColorClicked: ThemeManager.surface2
    backgroundColorDisabled: backgroundColor

    borderColor: ThemeManager.surface1
    borderColorHovered: ThemeManager.surface3
    borderColorClicked: collapsed ? ThemeManager.primary0 : ThemeManager.surface3
    borderColorDisabled: borderColor
}