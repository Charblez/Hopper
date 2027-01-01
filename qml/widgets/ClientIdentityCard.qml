//---------------------------------------------------------------------------
// Filename: ClientIdentityCard.qml
// Author: Charles Bassani
// Description: Client name and icon editors
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
DashboardCard
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Client client

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias name: nameField.text

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal nameAccepted()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    title: qsTr("Client")
    iconSource: "../../rsc/icons/gamepad.svg"

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    FileDialog
    {
        id: iconDialog
        title: qsTr("Choose a client icon")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Image files (*.png *.jpg *.jpeg *.bmp)")]
        onAccepted: ClientManager.changeClientIcon(root.client.id, selectedFile)
    }

    StyledRowLayout
    {
        Layout.fillWidth: true

        StyledTextField
        {
            id: nameField
            objectName: "clientName"
            Layout.fillWidth: true
            text: root.client.name
            placeholderText: qsTr("Client name")
            onAccepted: root.nameAccepted()
        }

        StyledButton
        {
            implicitWidth: ThemeManager.fieldHeightPx
            secondary: true
            iconSize: 16
            iconSource: "../../rsc/icons/image.svg"
            onClicked: iconDialog.open()

            StyledToolTip
            {
                visible: parent.hovered
                text: qsTr("Change client icon")
            }
        }
    }
}
