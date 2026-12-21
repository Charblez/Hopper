//---------------------------------------------------------------------------
// Filename: ServerConfirmationPopup.qml
// Author: Charles Bassani
// Description: Makes the user type the server's name before its
//              world is reset or the server is deleted
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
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
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool _isDelete: false
    readonly property bool _matches: confirmationField.text === root.server.name

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function confirmDelete()
    {
        _isDelete = true
        open()
    }

    function confirmReset()
    {
        _isDelete = false
        open()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    width: 420
    padding: ThemeManager.contentSpacingPx * 2
    closePolicy: Popup.CloseOnEscape

    onOpened:
    {
        confirmationField.text = ""
        confirmationField.forceActiveFocus()
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: StyledColumnLayout
    {
        spacing: ThemeManager.contentSpacingPx * 1.5

        StyledRowLayout
        {
            Layout.fillWidth: true
            spacing: 10

            SvgIcon
            {
                source: root._isDelete ? "../../rsc/icons/trash.svg" : "../../rsc/icons/refresh.svg"
                size: 22
                color: ThemeManager.bad
            }

            StyledText
            {
                text: root._isDelete ? qsTr("Delete server?") : qsTr("Reset world?")
                font.pixelSize: 20
                font.weight: Font.DemiBold
            }
        }

        StyledText
        {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: ThemeManager.contrastDull
            text: qsTr("Type “%1” to confirm.").arg(root.server.name)
        }

        StyledTextField
        {
            id: confirmationField
            Layout.fillWidth: true
            placeholderText: root.server.name
            onAccepted: confirmButton.clicked()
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
                id: confirmButton
                implicitWidth: 136
                iconSize: 15
                iconSource: root._isDelete ? "../../rsc/icons/trash.svg" : "../../rsc/icons/refresh.svg"
                text: root._isDelete ? qsTr("Delete") : qsTr("Reset world")
                enabled: root._matches
                backgroundColor: ThemeManager.bad
                backgroundColorHovered: ThemeManager.danger
                borderColor: backgroundColor
                onClicked:
                {
                    if(!root._matches) return
                    if(root._isDelete)
                    {
                        if(ServerManager.deleteServer(root.server.id, confirmationField.text))
                            ApplicationWindow.window.sideBar.openPage("../pages/HomePage.qml", StackView.Immediate)
                    }
                    else ServerManager.resetWorld(root.server.id, confirmationField.text)
                    root.close()
                }
            }
        }
    }
}
