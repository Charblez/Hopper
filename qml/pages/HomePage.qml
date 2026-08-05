//---------------------------------------------------------------------------
// Filename: HomePage.qml
// Author: Charles Bassani
// Description: Home page for hopper dashboard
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

    Rectangle
    {
        anchors.fill: parent
        color: ThemeManager.surface0
    }

    ColumnLayout
    {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout
        {
            Layout.fillWidth: true

            Text
            {
                text: "Home"
                color: ThemeManager.contrast
                font.family: ThemeManager.font
                font.weight: Font.DemiBold
                font.pixelSize: 26

                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
            }

            HorizontalSpacer {}

            StyledButton
            {
                enabled: NetworkConnectionManager.connectionState === NetworkConnectionManager.ONLINE

                text: "New Server"
                backgroundColor: ThemeManager.primary0
                backgroundColorHovered: ThemeManager.primary1
                backgroundColorDisabled: ThemeManager.surface2
                Layout.alignment: Qt.AlignRight | Qt.AlignTop

                Layout.preferredHeight: ThemeManager.outerRadiusPx * 2
                Layout.preferredWidth: 120
                radius: ThemeManager.outerRadiusPx

                font.family: ThemeManager.font
                font.pixelSize: 12
                font.weight: Font.Medium
            }
        }

        Text
        {
            text: "Manage your local Minecraft servers"
            color: ThemeManager.contrastDull
            font.family: ThemeManager.font
            font.pixelSize: 12
            Layout.alignment: Qt.AlignLeft | Qt.AlignTop
        }

        Rectangle
        {
            Layout.fillHeight: true
            Layout.fillWidth: true
            color: ThemeManager.surface1
            radius: ThemeManager.outerRadiusPx
        }
    }
}
