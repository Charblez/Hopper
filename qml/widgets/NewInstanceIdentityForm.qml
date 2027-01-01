//---------------------------------------------------------------------------
// Filename: NewInstanceIdentityForm.qml
// Author: Charles Bassani
// Description: Name and icon of a server or client that is about to be
//              created
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property bool forClient: false
    property string iconUrl: ""
    readonly property bool nameValid: name.length > 0 && !_nameTaken

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property QtObject _list: forClient ? ClientManager.clientListModel : ServerManager.serverListModel
    readonly property bool _nameTaken: _list.containsName(nameField.text)
    property bool _nameTouched: false    //An empty name is only a mistake once one was typed

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias name: nameField.text

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function reset()
    {
        name = ""
        iconUrl = ""
        _nameTouched = false
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    spacing: ThemeManager.contentSpacingPx * 1.5

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    FileDialog
    {
        id: iconDialog
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Image files (*.png *.jpg *.jpeg *.bmp)")]
        onAccepted: root.iconUrl = selectedFile
    }

    ServerIcon
    {
        Layout.alignment: Qt.AlignTop
        Layout.preferredHeight: 58
        Layout.preferredWidth: 58
        borderWidth: 2
        serverName: nameField.text
        source: root.iconUrl
    }

    StyledColumnLayout /* Name */
    {
        Layout.fillWidth: true
        spacing: 4

        StyledText
        {
            text: qsTr("Name")
            font: ThemeManager.captionFont
            color: ThemeManager.contrastDull
        }

        StyledRowLayout
        {
            Layout.fillWidth: true

            StyledTextField
            {
                id: nameField
                objectName: "newInstanceName"
                Layout.fillWidth: true
                placeholderText: root.forClient ? qsTr("My Client") : qsTr("My World")
                onTextChanged: if(text.length > 0) root._nameTouched = true

                validator: RegularExpressionValidator
                {
                    regularExpression: /^[^\\/:*?"<>|]+$/
                }
            }

            StyledButton /* Choose or Remove Icon */
            {
                implicitWidth: ThemeManager.fieldHeightPx
                secondary: true
                iconSize: 16
                iconSource: root.iconUrl.length > 0 ? "../../rsc/icons/cross.svg" : "../../rsc/icons/image.svg"
                onClicked: root.iconUrl.length > 0 ? root.iconUrl = "" : iconDialog.open()

                StyledToolTip
                {
                    visible: parent.hovered
                    text: root.iconUrl.length > 0 ? qsTr("Remove icon") : qsTr("Choose an icon")
                }
            }
        }

        StyledText /* Problem */
        {
            objectName: "newInstanceNameProblem"
            font: ThemeManager.captionFont
            color: ThemeManager.bad
            text: root._nameTaken ? (root.forClient ? qsTr("Another client already has this name.")
                                                : qsTr("Another server already has this name."))
                  : root._nameTouched && root.name.length === 0 ? qsTr("Enter a name.") : ""
        }
    }
}
