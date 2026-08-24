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
            implicitHeight: ThemeManager.fieldHeightPx

            StyledText
            {
                text: "Settings"
                font.pixelSize: 26
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
            }

            HorizontalSpacer {}

            Item { implicitHeight: ThemeManager.fieldHeightPx }
        }

        //-------------------------------------------------------------------
        // Tip Text
        //-------------------------------------------------------------------
        StyledText
        {
            text: "Manage your app settings"
            color: ThemeManager.contrastDull
            Layout.alignment: Qt.AlignLeft | Qt.AlignTop
        }

        StyledRowLayout
        {
            Layout.fillHeight: true
            Layout.fillWidth: true

            Rectangle
            {
                Layout.fillHeight: true
                implicitWidth: 200
                radius: ThemeManager.outerRadiusPx
                color: ThemeManager.surface1
                border.width: ThemeManager.borderWidthPx
                border.color: ThemeManager.surface2

                StyledColumnLayout
                {
                    anchors.fill: parent
                    anchors.margins: ThemeManager.contentSpacingPx

                    ButtonGroup { id: settingsPageButtonGroup }

                    VerticalSpacer {}

                    PageSelectorRadioButton
                    {
                        ButtonGroup.group: settingsPageButtonGroup
                        text: "App"
                        checked: true
                    }

                    PageSelectorRadioButton
                    {
                        ButtonGroup.group: settingsPageButtonGroup
                        text: "Defaults"
                        checked: true
                    }

                    PageSelectorRadioButton
                    {
                        ButtonGroup.group: settingsPageButtonGroup
                        text: "Network"
                        checked: true
                    }

                    VerticalSpacer {}
                }
            }

            Rectangle
            {
                Layout.fillHeight: true
                Layout.fillWidth: true
                radius: ThemeManager.outerRadiusPx
                color: ThemeManager.surface1
                border.width: ThemeManager.borderWidthPx
                border.color: ThemeManager.surface2

                StackView
                {
                    id: settingsStackView

                    anchors.fill: parent
                    anchors.margins: ThemeManager.contentSpacingPx
                }
            }
        }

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
