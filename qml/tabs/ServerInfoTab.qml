//---------------------------------------------------------------------------
// Filename: ServerInfoTab.qml
// Author: Charles Bassani
// Description:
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
    StyledColumnLayout
    {
        anchors.fill: parent

        StyledRowLayout
        {
            Layout.fillWidth: true

            StyledText
            {
                text: "Delete Server"
                color: ThemeManager.contrastDull
                Layout.preferredWidth: 240
            }

            HorizontalSpacer {}

            StyledButton
            {
                text: "Delete"

                backgroundColor: ThemeManager.bad
                backgroundColorHovered: ThemeManager.bad
                backgroundColorClicked: ThemeManager.bad

                borderWidth: 0

                onClicked:
                {
                    ApplicationWindow.window.sideBar.openPage("../pages/HomePage.qml", StackView.Immediate)
                    ServerManager.deleteServer(server.id)
                }
            }
        }

        VerticalSpacer {}
    }
}
