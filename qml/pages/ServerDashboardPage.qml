//---------------------------------------------------------------------------
// Filename: ServerDashboardPage.qml
// Author: Charles Bassani
// Description: Side bar for app navigation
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
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Rectangle /* Background */
    {
        anchors.fill: parent
        color: ThemeManager.surface0
    }

    StyledText
    {
        text: server.name
        anchors.centerIn: parent
        color: ThemeManager.contrast
        font.pixelSize: 30
    }
}
