//---------------------------------------------------------------------------
// Filename: TabHeader.qml
// Author: Charles Bassani
// Description: Title and summary at the top of a dashboard tab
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
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string title
    property string description

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    Layout.fillWidth: true
    spacing: 4
    visible: title.length > 0 || description.length > 0

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledText /* Title */
    {
        text: root.title
        font.pixelSize: 24
        font.weight: Font.DemiBold
    }

    StyledText /* Description */
    {
        Layout.fillWidth: true
        text: root.description
        color: ThemeManager.contrastDull
        wrapMode: Text.WordWrap
    }
}
