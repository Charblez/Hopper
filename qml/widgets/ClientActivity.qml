//---------------------------------------------------------------------------
// Filename: ClientActivity.qml
// Author: Charles Bassani
// Description: What a client is downloading or checking, and how far it is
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
    required property Client client

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    visible: controls.preparing || problem.text.length > 0
    Layout.fillWidth: true

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    InstanceControls
    {
        id: controls
        instance: root.client
    }

    StyledProgressBar
    {
        objectName: "clientProgress"
        Layout.preferredWidth: 180
        visible: controls.preparing
        value: root.client.progress
    }

    StyledText
    {
        visible: controls.preparing && root.client.progress >= 0
        text: qsTr("%1%").arg(Math.floor(root.client.progress * 100))
        font: ThemeManager.captionFont
    }

    StyledText
    {
        Layout.fillWidth: true
        visible: controls.preparing
        text: controls.activity
        font: ThemeManager.captionFont
        color: ThemeManager.contrastDull
    }

    StyledText /* Why it crashed or couldn't start */
    {
        id: problem
        Layout.fillWidth: true
        text: controls.preparing ? "" : root.client.statusMessage
        color: ThemeManager.bad
    }
}
