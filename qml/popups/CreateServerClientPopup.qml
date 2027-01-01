//---------------------------------------------------------------------------
// Filename: CreateServerClientPopup.qml
// Author: Charles Bassani
// Description: Offers to create the client a server's Play button launches
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledPopup
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "createServerClientPopup"
    width: 420
    padding: ThemeManager.contentSpacingPx * 2

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: StyledColumnLayout
    {
        spacing: ThemeManager.contentSpacingPx * 1.5

        StyledText
        {
            text: qsTr("Create a client?")
            font: ThemeManager.headingFont
        }

        StyledText
        {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: ThemeManager.contrastDull
            text: root.server.flavorInfo.contentDirName === "mods"
                  ? qsTr("It gets the same version and mods as this server.")
                  : qsTr("It gets the same version as this server.")
        }

        StyledRowLayout
        {
            Layout.fillWidth: true

            StyledButton
            {
                implicitWidth: 100
                text: qsTr("Cancel")
                secondary: true
                onClicked: root.close()
            }

            HorizontalSpacer {}

            StyledButton
            {
                objectName: "createServerClientButton"
                implicitWidth: 100
                text: qsTr("Create")
                onClicked:
                {
                    ClientManager.createClientForServer(root.server)
                    root.close()
                }
            }
        }
    }
}
