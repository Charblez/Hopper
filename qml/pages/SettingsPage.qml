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

        StyledText /* Header tip */
        {
            text: "Manage your app settings"
            color: ThemeManager.contrastDull
            Layout.alignment: Qt.AlignLeft | Qt.AlignTop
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
                        checked: true
                        iconSource: "../../rsc/icons/settings.svg"
                        onClicked: settingsPageStackView.replace("../tabs/AppSettingsTab.qml", StackView.Immediate)
                    }

                    TabSelectorRadioButton
                    {
                        text: "Defaults"
                        iconSource: "../../rsc/icons/settings.svg"
                        onClicked: settingsPageStackView.replace("../tabs/DefaultsSettingsTab.qml", StackView.Immediate)
                    }
                }

                Separator {}

                StackView
                {
                    id: settingsPageStackView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    initialItem: "../tabs/AppSettingsTab.qml"
                }
            }
        }
    }
}
