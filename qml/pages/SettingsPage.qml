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
        // Settings Text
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
            ContainerRect
            {
                implicitWidth: 200
                implicitHeight: buttonsLayout.height + ThemeManager.contentSpacingPx * 2
                Layout.alignment: Qt.AlignTop

                StyledColumnLayout
                {
                    id: buttonsLayout
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.margins: ThemeManager.contentSpacingPx

                    PageSelectorButton
                    {
                        text: "App"
                        iconSource: "../../rsc/icons/settings.svg"
                    }

                    PageSelectorButton
                    {
                        text: "Defaults"
                        iconSource: "../../rsc/icons/settings.svg"
                    }
                }
            }

            ContainerRect
            {
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
        }
    }
}
