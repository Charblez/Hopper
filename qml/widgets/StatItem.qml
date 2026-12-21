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
            font: ThemeManager.captionFont
            color: ThemeManager.contrastDull
        }

        StyledText
        {
            Layout.fillWidth: true
            text: root.value
            font: ThemeManager.subheadingFont
            color: root.valueColor
        }
    }
}
