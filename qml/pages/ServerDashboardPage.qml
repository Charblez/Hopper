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

    StyledColumnLayout
    {
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx

        ContainerRect
        {
            Layout.fillWidth: true
            implicitHeight: headerLayout.implicitHeight + ThemeManager.contentSpacingPx * 2

            StyledColumnLayout
            {
                id: headerLayout
                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx

                StyledRowLayout
                {
                    Layout.fillWidth: true

                    StyledColumnLayout /* Server Text */
                    {
                        StyledText
                        {
                            text: server.name
                            font.pixelSize: 26
                        }

                        StyledText
                        {
                            text: server.flavorInfo.flavorString + " / " + server.versionInfo.version
                            color: ThemeManager.contrastDull
                        }
                    }

                    HorizontalSpacer {}

                    ServerStatusPill
                    {
                        status: server.status
                    }

                    StartStopButton
                    {
                        implicitWidth: ThemeManager.fieldHeightPx * 1.75
                        implicitHeight: implicitWidth

                        stoppable: server.status === Server.RUNNING
                                   || server.status === Server.STARTING
                                   || server.status === Server.STOPPING

                        startable: server.status === Server.STOPPED
                    }
                }

                Separator {}

                StyledRowLayout
                {
                    Layout.alignment: Qt.AlignHCenter

                    TabSelectorRadioButton
                    {
                        text: "Info"
                        checked: true
                    }

                    TabSelectorRadioButton
                    {
                        text: "Files"
                    }

                    TabSelectorRadioButton
                    {
                        text: "Console"
                    }
                }
            }
        }

        ContainerRect
        {
            Layout.fillWidth: true
            Layout.fillHeight: true

            StackView
            {
                id: serverDashboardStackview

                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx

                initialItem: "../tabs/ServerInfoTab.qml"
            }
        }
    }
}
