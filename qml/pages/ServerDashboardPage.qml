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

            StyledRowLayout
            {
                id: headerLayout

                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx

                StyledColumnLayout
                {

                    StyledText
                    {
                        text: server.name
                        font.pixelSize: 26
                        Layout.alignment: Qt.AlignLeft | Qt.AlignTop
                    }

                    StyledText
                    {
                        text: server.flavorInfo.flavorString + " / " + server.versionInfo.version
                        color: ThemeManager.contrastDull
                        Layout.alignment: Qt.AlignLeft | Qt.AlignTop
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

                    startable: server.status === Server.RUNNING
                               || server.status === Server.STARTING
                               || server.status === Server.STOPPING

                    stoppable: server.status === Server.STOPPED
                }
            }
        }

        VerticalSpacer {}
    }
}
