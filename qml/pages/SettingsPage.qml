//---------------------------------------------------------------------------
// Filename: SettingsPage.qml
// Author: Charles Bassani
// Description: Page for setting app settings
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
    id: root

    Rectangle
    {
        anchors.fill: parent
        color: ThemeManager.surface0
    }

    StyledColumnLayout
    {
        anchors.fill: parent
        anchors.margins: 12

        //-------------------------------------------------------------------
        // Home Text + New Server Button
        //-------------------------------------------------------------------
        StyledRowLayout
        {
            Layout.fillWidth: true

            StyledText
            {
                text: "Settings"
                font.pixelSize: 26
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
            }

            HorizontalSpacer {}
        }

        //-------------------------------------------------------------------
        // Tip Text
        //-------------------------------------------------------------------
        StyledText
        {
            text: "Manage your local Minecraft servers"
            color: ThemeManager.contrastDull
            Layout.alignment: Qt.AlignLeft | Qt.AlignTop
        }

        VerticalSpacer {}

        StyledRowLayout
        {
            StyledButton
            {
                enabled: AppConfigManager.unsavedChanges
                secondary: true
                text: "Revert"
                onClicked: AppConfigManager.undoChanges()
            }

            HorizontalSpacer {}

            StyledButton
            {
                enabled: AppConfigManager.unsavedChanges
                text: "Apply"
                onClicked: AppConfigManager.saveChanges()
            }
        }
    }
}
