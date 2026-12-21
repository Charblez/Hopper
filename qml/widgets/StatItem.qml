//---------------------------------------------------------------------------
// Filename: StatItem.qml
// Author: Charles Bassani
// Description: Flat icon, label and value shown directly on a card
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string iconSource: ""
    property string label: ""
    property string value: "—"
    property color valueColor: ThemeManager.contrast
    property color iconColor: ThemeManager.contrastDull
    property bool monospace: false

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    Layout.fillWidth: true
    spacing: 10

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    SvgIcon
    {
        Layout.alignment: Qt.AlignVCenter
        source: root.iconSource
        size: 18
        color: root.iconColor
    }

    StyledColumnLayout
    {
        Layout.fillWidth: true
        spacing: 1

        StyledText
        {
            Layout.fillWidth: true
            text: root.label
            font.pixelSize: 11
            font.weight: Font.Medium
            color: ThemeManager.contrastDull
        }

        StyledText
        {
            Layout.fillWidth: true
            text: root.value
            font.family: root.monospace ? ThemeManager.monoFont : ThemeManager.font
            font.pixelSize: 14
            font.weight: Font.DemiBold
            color: root.valueColor
        }
    }
}
