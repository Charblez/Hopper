//---------------------------------------------------------------------------
// Filename: SignEulaPopup.qml
// Author: Charles Bassani
// Description: Popup for signing minecraft EULA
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
StyledPopup
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property Server _server: null

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function setId(id)
    {
        _server = ServerManager.serverListModel.getServer(id)
        if(_server) root.open()
        else root.close()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    onClosed:
    {
        root._server = null
        iAgreeCB.checked = false
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledColumnLayout
    {
        anchors.fill: parent

        SectionHeader
        {
            text: `Sign EULA (${_server?.name ?? ""})`
            font.pixelSize: 20
            leftBarOn: false
            rightBarOn: false
        }

        StyledRowLayout
        {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignHCenter

            StyledCheckBox
            {
                id: iAgreeCB
            }

            StyledText
            {
                text: 'I agree to the <a href="https://www.minecraft.net/en-us/eula">Minecraft EULA</a>'
                textFormat: Text.StyledText
                linkColor: ThemeManager.primary0

                onLinkActivated: (link) =>
                {
                    Qt.openUrlExternally(link)
                }

                HoverHandler
                {
                    enabled: parent.hoveredLink
                    cursorShape: Qt.PointingHandCursor
                }
            }
        }

        StyledRowLayout
        {
            Layout.fillWidth: true

            StyledButton
            {
                text: "Cancel"
                onClicked: root.close()
            }

            HorizontalSpacer {}

            StyledButton
            {
                text: "Sign"
                enabled: iAgreeCB.checked && _server !== null

                onClicked:
                {
                    if(_server?.id !== undefined)
                    {
                        ServerManager.signServerEULA(_server.id)
                        root.close()
                    }
                }
            }
        }
    }




}
