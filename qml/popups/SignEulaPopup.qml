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
    ColumnLayout
    {
        spacing: ThemeManager.contentSpacingPx
        anchors.fill: parent

        SectionHeader
        {
            text: `Sign EULA (${_server?.name ?? ""})`
            font.pixelSize: 20
            leftBarOn: false
            rightBarOn: false
        }

        RowLayout
        {
            Layout.fillWidth: true
            spacing: ThemeManager.contentSpacingPx
            Layout.alignment: Qt.AlignHCenter

            StyledCheckBox
            {
                id: iAgreeCB
            }

            Text
            {
                text: 'I agree to the <a href="https://www.minecraft.net/en-us/eula">Minecraft EULA</a>'
                textFormat: Text.StyledText
                linkColor: ThemeManager.primary0
                font.family: ThemeManager.font
                font.weight: Font.DemiBold
                color: ThemeManager.contrast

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

        RowLayout
        {
            Layout.fillWidth: true
            spacing: ThemeManager.contentSpacingPx

            StyledButton
            {
                text: "Cancel"
                Layout.preferredWidth: 120

                onClicked: root.close()
            }

            HorizontalSpacer {}

            StyledButton
            {
                text: "Sign"
                enabled: iAgreeCB.checked && _server !== null
                Layout.preferredWidth: 120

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
    // Properties
    //-----------------------------------------------------------------------
    property Server _server: null
}
