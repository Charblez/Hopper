//---------------------------------------------------------------------------
// Filename: SectionHeader.qml
// Author: Charles Bassani
// Description: Header for a section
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
RowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property color barColor: ThemeManager.surface3
    property color textColor: ThemeManager.contrast
    property bool leftBarOn: true
    property bool rightBarOn: true

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias text: headerText.text
    property alias font: headerText.font

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    Layout.fillWidth: true

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Rectangle /* Left Bar */
    {
        visible: (leftBarOn || !rightBarOn)
        Layout.fillWidth: true
        height: root.rightBarOn ? 2 : 0
        color: root.barColor
    }

    StyledText /* Section Text */
    {
        id: headerText
        color: root.textColor
        visible: text.length > 0
        opacity: text.length > 0 ? 1.0 : 0.0
        Behavior on opacity { StyledNumberAnimation {} }
    }

    Rectangle /* Right Bar */
    {
        Layout.fillWidth: true
        height: root.rightBarOn ? 2 : 0
        color: root.barColor
    }    
}
