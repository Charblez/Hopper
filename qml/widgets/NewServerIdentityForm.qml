//---------------------------------------------------------------------------
// Filename: NewServerIdentityForm.qml
// Author: Charles Bassani
// Description: Name and icon of a server that is about to be created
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
    property string iconUrl: ""
    property bool resettable: false
    readonly property bool nameValid: !ServerManager.serverListModel.containsName(serverNameTF.text)
                                      && serverNameTF.text !== ""

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias name: serverNameTF.text

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal resetRequested()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    FileDialog /* Server Icon Dialog */
    {
        id: serverIconDialog

        fileMode: FileDialog.OpenFile
        nameFilters: ["Image files (*.png *.jpg *.jpeg *.bmp)"]
        onAccepted: root.iconUrl = selectedFile
    }

    ServerIcon /* Server Icon */
    {
        Layout.preferredHeight: serverNameColumn.implicitHeight
        Layout.preferredWidth: serverNameColumn.implicitHeight
        font.pixelSize: 24

        borderWidth: 2
        blur: iconHoverHandler.hovered

        serverName: serverNameTF.text
        source: root.iconUrl

        HoverHandler
        {
            id: iconHoverHandler
        }

        /* Remove Icon Button */
        StyledButton
        {
            implicitHeight: ThemeManager.fieldHeightPx
            implicitWidth: height

            backgroundColor: ThemeManager.bad
            backgroundColorHovered: ThemeManager.bad
            contentColor: ThemeManager.contrast
            contentColorHovered: ThemeManager.contrast
            iconSource: "../../rsc/icons/cross.svg"

            anchors.centerIn: parent

            enabled: opacity > 0
            opacity: (root.iconUrl !== "" && iconHoverHandler.hovered) ? 1.0 : 0.0

            onClicked: root.iconUrl = ""

            Behavior on opacity { StyledNumberAnimation {} }
        }
    }

    StyledColumnLayout /* Server Name & Change Icon Button & Reset Button */
    {
        id: serverNameColumn

        StyledText /* Server Name Text */
        {
            text: root.nameValid ? "Server Name"
                  : serverNameTF.text === "" ? "Server Name Empty"
                  : "Server Name Taken"
            color: root.nameValid ? ThemeManager.contrast : ThemeManager.bad
        }

        StyledTextField /* Server Name TextField */
        {
            id: serverNameTF
            Layout.fillWidth: true
            placeholderText: "My World"

            validator: RegularExpressionValidator
            {
                regularExpression: /^[^\\/:*?"<>|]+$/
            }
        }

        /* Change Icon Button & Reset Button */
        RowLayout
        {
            StyledButton
            {
                text: "Change Icon"
                secondary: true
                onClicked: serverIconDialog.open()
            }

            HorizontalSpacer {}

            StyledButton
            {
                text: "Reset"
                enabled: root.resettable
                secondary: true
                onClicked: root.resetRequested()
            }
        }
    }
}
