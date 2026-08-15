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

    Connections
    {
        target: ServerManager

        function onPendingEULASignage(id)
        {
            signEulaPopup.setId(id)
        }
    }

    NewServerPopup
    {
        id: newServerPopup
        anchors.centerIn: parent
        blurSource: root
    }

    SignEulaPopup
    {
        id: signEulaPopup
        anchors.centerIn: parent
        blurSource: root
    }

    Rectangle
    {
        anchors.fill: parent
        color: ThemeManager.surface0
    }

    ActiveFocusCatcher {}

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
                Layout.alignment: Qt.AlignRight | Qt.AlignTop

                Layout.preferredWidth: 120
                radius: ThemeManager.outerRadiusPx

                onClicked: newServerPopup.open()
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

            ColumnLayout
            {
                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx * 2
                spacing: ThemeManager.contentSpacingPx
                RowLayout
                {
                    Layout.fillWidth: true
                    spacing: ThemeManager.contentSpacingPx
                    StyledTextField
                    {
                        iconSourceEmpty: "../../rsc/icons/search.svg"
                        Layout.fillWidth: true

                        placeholderText: "Search Servers"
                    }

                    Text
                    {
                        text: ServerManager.totalServers + (ServerManager.totalServers === 1 ? " server" : " servers")
                        color: ThemeManager.contrastDull
                        font.family: ThemeManager.font
                        font.weight: Font.DemiBold
                    }
                }

                Rectangle
                {
                    Layout.fillWidth: true
                    height: 2
                    color: ThemeManager.surface2
                }

                ScrollView
                {
                    id: serverCardScrollView

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    clip: true

                    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

                    TapHandler
                    {
                        onTapped: serverCardScrollView.forceActiveFocus()
                    }

                    GridLayout
                    {
                        id: serverCardLayout

                        readonly property int cardWidth:
                        {
                            switch(serverCardRepeater.serverCardSize)
                            {
                                case ServerCard.CardSizes.SMALL: return 175
                                case ServerCard.CardSizes.MEDIUM: return 250
                                case ServerCard.CardSizes.LARGE: return 325
                                default: return 250
                            }
                        }

                        x: Math.max(0, (serverCardScrollView.availableWidth - width) / 2)
                        rowSpacing: ThemeManager.contentSpacingPx
                        columnSpacing: ThemeManager.contentSpacingPx

                        columns: Math.max(1, Math.floor(
                                              (serverCardScrollView.availableWidth + serverCardLayout.columnSpacing) /
                                              (cardWidth + serverCardLayout.columnSpacing)))
                        width: columns * cardWidth + (columns - 1) * columnSpacing

                        Repeater
                        {
                            id: serverCardRepeater
                            property int serverCardSize: ServerCard.CardSizes.MEDIUM

                            model: ServerManager.serverListModel

                            delegate: ServerCard
                            {
                                required property Server modelData
                                server: modelData
                                size: serverCardRepeater.serverCardSize
                            }
                        }

                        Repeater
                        {
                            model: serverCardRepeater.count < serverCardLayout.columns ? serverCardLayout.columns - serverCardRepeater.count : 0

                            delegate: Item
                            {
                                width: serverCardLayout.cardWidth
                            }
                        }
                    }
                }
            }
        }
    }
}
