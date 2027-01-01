//---------------------------------------------------------------------------
// Filename: InstanceConfirmationPopup.qml
// Author: Charles Bassani
// Description: Makes the user type the server's or client's name before
//              it is deleted or its world is reset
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
    required property GameInstance instance

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool _isDelete: false
    readonly property bool _matches: confirmationField.text === root.instance.name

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
    InstanceControls
    {
        id: controls
        instance: root.instance
    }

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
                text: !root._isDelete ? qsTr("Reset world?")
                      : root.instance.isClient ? qsTr("Delete client?") : qsTr("Delete server?")
                font: ThemeManager.headingFont
            }
        }

        StyledText
        {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            color: ThemeManager.contrastDull
            text: qsTr("Type “%1” to confirm.").arg(root.instance.name)
        }

        StyledTextField
        {
            id: confirmationField
            Layout.fillWidth: true
            placeholderText: root.instance.name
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
                        if(controls.remove(confirmationField.text))
                            ApplicationWindow.window.sideBar.leaveInstance()
                    }
                    else ServerManager.resetWorld(root.instance.id, confirmationField.text)
                    root.close()
                }
            }
        }
    }
}
