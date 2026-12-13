//---------------------------------------------------------------------------
// Filename: ServerInfoTab.qml
// Description: General server management
//---------------------------------------------------------------------------
import Hopper 1.0

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

Item
{
    id: root
    required property Server server

    property string feedbackText: ""
    property bool feedbackSuccess: true
    property bool upnpMapped: ServerManager.isUpnpMapped(server.id)
    property bool upnpBusy: ServerManager.isUpnpBusy(server.id)

    //Quotes arguments with spaces so the text splits back the same way
    function joinArgs(args)
    {
        return args.filter(arg => arg.trim().length > 0)
                   .map(arg => arg.indexOf(" ") >= 0 ? "\"" + arg + "\"" : arg)
                   .join(" ")
    }

    function showFeedback(message, success)
    {
        feedbackText = message
        feedbackSuccess = success
        feedbackTimer.restart()
    }

    Timer
    {
        id: feedbackTimer
        interval: 6000
        onTriggered: root.feedbackText = ""
    }

    Connections
    {
        target: ServerManager
        function onServerNetworkChanged(id)
        {
            if(id !== root.server.id) return
            root.upnpMapped = ServerManager.isUpnpMapped(id)
            root.upnpBusy = ServerManager.isUpnpBusy(id)
        }
        function onServerActionFinished(id, action, success, message)
        {
            if(id === root.server.id) root.showFeedback(message, success)
        }
    }

    FileDialog
    {
        id: iconDialog
        title: qsTr("Choose a server icon")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Image files (*.png *.jpg *.jpeg *.bmp)")]
        onAccepted: ServerManager.changeServerIcon(root.server.id, selectedFile)
    }

    StyledPopup
    {
        id: confirmationPopup
        width: 480
        padding: ThemeManager.contentSpacingPx * 1.5
        closePolicy: Popup.CloseOnEscape

        property string action: ""
        readonly property bool matches: confirmationField.text === root.server.name

        onOpened:
        {
            confirmationField.text = ""
            confirmationField.forceActiveFocus()
        }

        contentItem: StyledColumnLayout
        {
            spacing: ThemeManager.contentSpacingPx

            StyledText
            {
                text: confirmationPopup.action === "delete"
                      ? qsTr("Delete server?") : qsTr("Reset world?")
                font.pixelSize: 22
                font.weight: Font.DemiBold
            }

            StyledText
            {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                color: ThemeManager.contrastDull
                text: confirmationPopup.action === "delete"
                      ? qsTr("This permanently deletes the server and every file inside it. This cannot be undone.")
                      : qsTr("This permanently deletes the current world. A fresh world will be generated the next time the server starts.")
            }

            StyledText
            {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Type “%1” to continue.").arg(root.server.name)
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
                HorizontalSpacer {}
                StyledButton
                {
                    text: qsTr("Cancel")
                    secondary: true
                    onClicked: confirmationPopup.close()
                }
                StyledButton
                {
                    id: confirmButton
                    implicitWidth: 150
                    text: confirmationPopup.action === "delete"
                          ? qsTr("Delete permanently") : qsTr("Reset world")
                    enabled: confirmationPopup.matches
                    backgroundColor: ThemeManager.bad
                    backgroundColorHovered: ThemeManager.danger
                    borderColor: backgroundColor
                    onClicked:
                    {
                        if(!confirmationPopup.matches) return
                        if(confirmationPopup.action === "delete")
                        {
                            if(ServerManager.deleteServer(root.server.id, confirmationField.text))
                                ApplicationWindow.window.sideBar.openPage("../pages/HomePage.qml", StackView.Immediate)
                        }
                        else ServerManager.resetWorld(root.server.id, confirmationField.text)
                        confirmationPopup.close()
                    }
                }
            }
        }
    }


    ScrollView
    {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        StyledColumnLayout
        {
            width: parent.width
            spacing: ThemeManager.contentSpacingPx * 2


            FeedbackBanner
            {
                text: root.feedbackText
                kind: root.feedbackSuccess ? "good" : "bad"
            }

            DashboardCard
            {
                title: qsTr("Identity")

                StyledRowLayout
                {
                    Layout.fillWidth: true
                    spacing: ThemeManager.contentSpacingPx * 2

                    ServerIcon /* Icon, click to change */
                    {
                        Layout.preferredWidth: 96
                        Layout.preferredHeight: 96
                        radius: ThemeManager.outerRadiusPx
                        source: root.server.iconPath
                        serverName: root.server.name
                        font.pixelSize: 26
                        borderWidth: 2
                        blur: iconHover.hovered

                        HoverHandler { id: iconHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: iconDialog.open() }

                        StyledText
                        {
                            anchors.centerIn: parent
                            text: qsTr("Change")
                            opacity: iconHover.hovered ? 1.0 : 0.0
                        }
                    }

                    StyledColumnLayout
                    {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter

                        StyledText { text: qsTr("Server name") }

                        StyledRowLayout
                        {
                            Layout.fillWidth: true
                            StyledTextField
                            {
                                id: nameField
                                Layout.fillWidth: true
                                text: root.server.name
                                onAccepted: saveNameButton.clicked()
                            }
                            StyledButton
                            {
                                id: saveNameButton
                                text: qsTr("Save")
                                enabled: nameField.text.trim().length > 0
                                         && nameField.text.trim() !== root.server.name
                                         && (!ServerManager.serverListModel.containsName(nameField.text.trim())
                                             || nameField.text.trim().toLowerCase() === root.server.name.toLowerCase())
                                onClicked: ServerManager.renameServer(root.server.id, nameField.text)
                            }
                        }
                    }
                }
            }

            DashboardCard
            {
                id: motdCard
                objectName: "motdCard"
                title: qsTr("Message of the day")
                visible: motdProperties.exists

                ServerPropertiesModel
                {
                    id: motdProperties
                    objectName: "motdProperties"
                    server: root.server
                    onLoaded: motdEditor.motd = value("motd")
                    onDirtyChanged: if(!dirty) motdEditor.motd = value("motd")
                }

                MotdEditor
                {
                    id: motdEditor
                    Layout.fillWidth: true
                    serverName: root.server.name
                    iconSource: root.server.iconPath
                    maxPlayers: motdProperties.count > 0 ? motdProperties.value("max-players") || "20" : "20"
                    onEdited: (motd) => motdProperties.setValue("motd", motd)
                }

                StyledRowLayout
                {
                    Layout.fillWidth: true
                    StyledButton
                    {
                        text: qsTr("Revert")
                        secondary: true
                        enabled: motdProperties.dirty
                        onClicked: motdProperties.revert()
                    }
                    HorizontalSpacer {}
                    StyledText
                    {
                        color: ThemeManager.bad
                        text: motdProperties.errorText
                    }
                    StyledButton
                    {
                        text: qsTr("Save")
                        enabled: motdProperties.dirty
                        onClicked: motdProperties.save()
                    }
                }
            }

            DashboardCard
            {
                id: javaCard
                title: qsTr("Java")

                readonly property bool dirty: javaPicker.path !== root.server.javaBinary
                                              || Number(xmsField.text) !== root.server.javaXms
                                              || Number(xmxField.text) !== root.server.javaXmx
                                              || argsField.text !== root.joinArgs(root.server.javaArgs)
                readonly property bool valid: xmsField.acceptableInput && xmxField.acceptableInput
                                              && Number(xmxField.text) >= Number(xmsField.text)

                function restore()
                {
                    javaPicker.path = root.server.javaBinary
                    xmsField.text = root.server.javaXms
                    xmxField.text = root.server.javaXmx
                    argsField.text = root.joinArgs(root.server.javaArgs)
                }

                Component.onCompleted: restore()

                SettingsField
                {
                    label: qsTr("Runtime")
                    JavaRuntimePicker
                    {
                        id: javaPicker
                        objectName: "serverJavaRuntime"
                        Layout.fillWidth: true
                        minecraftVersion: root.server.versionInfo.version
                    }
                }

                SettingsField
                {
                    label: qsTr("Memory (MB)")
                    StyledTextField
                    {
                        id: xmsField
                        Layout.fillWidth: true
                        placeholderText: qsTr("Min")
                        validator: IntValidator { bottom: 1 }
                    }
                    StyledTextField
                    {
                        id: xmxField
                        Layout.fillWidth: true
                        placeholderText: qsTr("Max")
                        validator: IntValidator { bottom: 1 }
                    }
                }

                SettingsField
                {
                    label: qsTr("JVM arguments")
                    StyledTextField
                    {
                        id: argsField
                        Layout.fillWidth: true
                        placeholderText: "-XX:+UseG1GC"
                    }
                }

                StyledRowLayout
                {
                    Layout.fillWidth: true
                    StyledButton
                    {
                        text: qsTr("Revert")
                        secondary: true
                        enabled: javaCard.dirty
                        onClicked: javaCard.restore()
                    }
                    HorizontalSpacer {}
                    StyledText
                    {
                        visible: !javaCard.valid
                        color: ThemeManager.bad
                        text: qsTr("Max RAM must be at least min RAM.")
                    }
                    StyledButton
                    {
                        text: qsTr("Save")
                        enabled: javaCard.dirty && javaCard.valid
                        onClicked:
                        {
                            if(ServerManager.updateJavaSettings(root.server.id, javaPicker.path,
                                                                Number(xmsField.text), Number(xmxField.text),
                                                                argsField.text))
                                javaCard.restore()
                        }
                    }
                }
            }

            DashboardCard
            {
                title: qsTr("Network")

                SettingsField
                {
                    label: qsTr("UPnP port forwarding")
                    description: qsTr("TCP port %1").arg(ServerManager.serverPort(root.server.id) || qsTr("unknown"))
                    StyledText
                    {
                        text: root.upnpMapped ? qsTr("Active") : qsTr("Off")
                        color: root.upnpMapped ? ThemeManager.good : ThemeManager.contrastDull
                    }
                    StyledButton
                    {
                        text: root.upnpBusy ? qsTr("Working…")
                              : root.upnpMapped ? qsTr("Remove") : qsTr("Set up")
                        enabled: !root.upnpBusy && ServerManager.serverPort(root.server.id) > 0
                        secondary: root.upnpMapped
                        onClicked:
                        {
                            if(root.upnpMapped) ServerManager.removeUpnpRule(root.server.id)
                            else ServerManager.addUpnpRule(root.server.id)
                        }
                    }
                }
            }

            DashboardCard
            {
                title: qsTr("Danger zone")
                titleColor: ThemeManager.bad
                border.color: ThemeManager.bad

                SettingsField
                {
                    label: qsTr("Reset world")
                    description: qsTr("A new world generates on the next start.")
                    StyledButton
                    {
                        text: qsTr("Reset world")
                        secondary: true
                        enabled: root.server.status !== Server.RUNNING
                                 && root.server.status !== Server.STARTING
                                 && root.server.status !== Server.STOPPING
                        borderColor: ThemeManager.bad
                        borderColorHovered: ThemeManager.danger
                        onClicked:
                        {
                            confirmationPopup.action = "reset"
                            confirmationPopup.open()
                        }
                    }
                }
                SettingsField
                {
                    label: qsTr("Delete server")
                    description: qsTr("Removes the server and all of its files.")
                    StyledButton
                    {
                        text: qsTr("Delete server")
                        backgroundColor: ThemeManager.bad
                        backgroundColorHovered: ThemeManager.danger
                        borderColor: backgroundColor
                        onClicked:
                        {
                            confirmationPopup.action = "delete"
                            confirmationPopup.open()
                        }
                    }
                }
            }
        }
    }
}
