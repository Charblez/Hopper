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

    StyledColumnLayout
    {
        anchors.fill: parent
        anchors.margins: 12

        StyledRowLayout /* Header */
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

        ContainerRect /* Main content */
        {
            Layout.fillWidth: true
            Layout.fillHeight: true

            StyledColumnLayout
            {
                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx

                StyledRowLayout /* Settings tab selectors */
                {
                    Layout.alignment: Qt.AlignHCenter

                    TabSelectorRadioButton
                    {
                        text: "App"
                        checked: settingsPageStackView.currentIndex === 0
                        iconSource: "../../rsc/icons/window.svg"
                        onClicked: settingsPageStackView.currentIndex = 0
                    }

                    TabSelectorRadioButton
                    {
                        text: "Defaults"
                        checked: settingsPageStackView.currentIndex === 1
                        iconSource: "../../rsc/icons/sliders.svg"
                        onClicked: settingsPageStackView.currentIndex = 1
                    }

                    TabSelectorRadioButton
                    {
                        text: "Network"
                        checked: settingsPageStackView.currentIndex === 2
                        iconSource: "../../rsc/icons/globe.svg"
                        onClicked: settingsPageStackView.currentIndex = 2
                    }
                }

                Separator {}

                StackLayout
                {
                    id: settingsPageStackView
                    objectName: "settingsTabs"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    AppSettingsTab { objectName: "appSettingsTab" }
                    DefaultsSettingsTab { objectName: "defaultsSettingsTab" }
                    NetworkSettingsTab { objectName: "networkSettingsTab" }
                }
            }
        }
    }
}
