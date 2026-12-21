//---------------------------------------------------------------------------
// Filename: ServerIdentityCard.qml
// Author: Charles Bassani
// Description: Server list preview with the name, icon and MOTD editors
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
    required property Server server
    required property ServerPropertiesModel propertiesModel
    property bool wide: false     //Side by side with another card

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool _motdExpanded: false
    readonly property string _maxPlayers: propertiesModel.count > 0 ? propertiesModel.value("max-players") || "20" : "20"

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias name: nameField.text
    property alias motd: motdEditor.motd

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal nameAccepted()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    title: qsTr("Server list")
    titlePixelSize: 16
    iconSource: "../../rsc/icons/window.svg"

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    FileDialog
    {
        id: iconDialog
        title: qsTr("Choose a server icon")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Image files (*.png *.jpg *.jpeg *.bmp)")]
        onAccepted: ServerManager.changeServerIcon(root.server.id, selectedFile)
    }

    MotdPreview
    {
        motd: root.propertiesModel.exists ? motdEditor.motd : qsTr("A Minecraft Server")
        serverName: nameField.text.trim().length > 0 ? nameField.text.trim() : root.server.name
        iconSource: root.server.iconPath
        maxPlayers: root._maxPlayers
    }

    StyledRowLayout /* Name, Icon & MOTD Controls */
    {
        Layout.fillWidth: true
        spacing: ThemeManager.contentSpacingPx

        StyledTextField
        {
            id: nameField
            Layout.fillWidth: true
            text: root.server.name
            placeholderText: qsTr("Server name")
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
                text: qsTr("Change server icon")
            }
        }

        StyledButton
        {
            implicitWidth: 96
            secondary: true
            enabled: root.propertiesModel.exists
            iconSize: 15
            iconSource: "../../rsc/icons/edit.svg"
            text: qsTr("MOTD")
            backgroundColor: root._motdExpanded ? ThemeManager.primaryFill : ThemeManager.surface2
            backgroundColorHovered: root._motdExpanded ? ThemeManager.primaryFill : ThemeManager.surface2
            borderColor: root._motdExpanded ? ThemeManager.primary0 : ThemeManager.surface3
            contentColor: root._motdExpanded ? ThemeManager.primary1 : ThemeManager.contrast
            onClicked: root._motdExpanded = !root._motdExpanded
            StyledToolTip
            {
                visible: parent.hovered
                text: root.propertiesModel.exists ? qsTr("Edit MOTD") : qsTr("Start server once to edit MOTD")
            }
        }
    }

    ExpandableSection
    {
        Layout.fillWidth: true
        open: root.propertiesModel.exists && root._motdExpanded

        contentItem: MotdEditor
        {
            id: motdEditor
            width: parent.width
            showPreview: false
            serverName: root.server.name
            iconSource: root.server.iconPath
            maxPlayers: root._maxPlayers
            onEdited: (motd) => root.propertiesModel.setValue("motd", motd)
        }
    }

    VerticalSpacer { visible: root.wide }
}
