//---------------------------------------------------------------------------
// Filename: ServerInfoTab.qml
// Author: Charles Bassani
// Description: General server overview and quick configuration
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool upnpMapped: ServerManager.isUpnpMapped(server.id)
    property bool upnpBusy: ServerManager.isUpnpBusy(server.id)
    property string shareAddress: ServerManager.serverAddress(server.id)
    property bool shareCopied: false
    property bool motdExpanded: false

    readonly property bool _wide: width >= 740
    readonly property bool _serverRunning: server.status === Server.RUNNING
                                           || server.status === Server.STARTING
                                           || server.status === Server.STOPPING

    readonly property bool _nameDirty: nameField.text.trim() !== root.server.name
    readonly property bool _nameValid:
    {
        const trimmed = nameField.text.trim()
        return trimmed.length > 0
               && (!ServerManager.serverListModel.containsName(trimmed)
                   || trimmed.toLowerCase() === root.server.name.toLowerCase())
    }

    readonly property bool _hasUnsavedChanges: _nameDirty || motdProperties.dirty || javaCard.dirty
    readonly property bool _canSaveAll: (!_nameDirty || _nameValid) && (!javaCard.dirty || javaCard.valid)
    readonly property string _dirtySummary:
    {
        let parts = []
        if(_nameDirty) parts.push(qsTr("Name"))
        if(motdProperties.dirty) parts.push(qsTr("MOTD"))
        if(javaCard.dirty) parts.push(qsTr("Java"))
        return parts.length > 0 ? qsTr("Unsaved changes: %1").arg(parts.join(", ")) : ""
    }

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Quotes arguments with spaces so the text splits back the same way
    function joinArgs(args)
    {
        return args.filter(arg => arg.trim().length > 0)
                   .map(arg => arg.indexOf(" ") >= 0 ? "\"" + arg + "\"" : arg)
                   .join(" ")
    }

    function showFeedback(message, success)
    {
        NotificationManager.show(message, success ? "good" : "bad")
    }

    function titleCase(value)
    {
        if(!value || value.length === 0) return "—"
        return value.charAt(0).toUpperCase() + value.slice(1)
    }

    function saveAll()
    {
        let ok = true
        if(_nameDirty && _nameValid)
        {
            if(!ServerManager.renameServer(root.server.id, nameField.text)) ok = false
        }
        if(motdProperties.dirty)
        {
            if(!motdProperties.save()) ok = false
        }
        if(javaCard.dirty && javaCard.valid)
        {
            if(ServerManager.updateJavaSettings(root.server.id, javaPicker.path,
                                                Number(xmsField.text), Number(xmxField.text),
                                                argsField.text))
            {
                javaCard.restore()
            }
            else ok = false
        }
        if(ok)
        {
            showFeedback(root._serverRunning
                         ? qsTr("Saved. Restart to apply.")
                         : qsTr("Saved."), true)
        }
    }

    function revertAll()
    {
        nameField.text = root.server.name
        if(motdProperties.dirty) motdProperties.revert()
        if(javaCard.dirty) javaCard.restore()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Dialogs, Models & Timers
    //-----------------------------------------------------------------------
    FileDialog
    {
        id: iconDialog
        title: qsTr("Choose a server icon")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Image files (*.png *.jpg *.jpeg *.bmp)")]
        onAccepted: ServerManager.changeServerIcon(root.server.id, selectedFile)
    }

    ServerPropertiesModel
    {
        id: motdProperties
        objectName: "motdProperties"
        server: root.server
        onLoaded: motdEditor.motd = value("motd")
        onDirtyChanged: if(!dirty) motdEditor.motd = value("motd")
    }

    Timer
    {
        id: shareCopiedTimer
        interval: 1800
        onTriggered: root.shareCopied = false
    }

    Connections
    {
        target: ServerManager
        function onServerNetworkChanged(id)
        {
            if(id !== root.server.id) return
            root.upnpMapped = ServerManager.isUpnpMapped(id)
            root.upnpBusy = ServerManager.isUpnpBusy(id)
            root.shareAddress = ServerManager.serverAddress(id)
        }
        function onServerActionFinished(id, action, success, message)
        {
            if(id === root.server.id) root.showFeedback(message, success)
        }
    }

    //-----------------------------------------------------------------------
    // Flat Icon Stat Component (sits directly on card surface, no sunken box)
    //-----------------------------------------------------------------------
    component StatItem: StyledRowLayout
    {
        property string iconSource: ""
        property string label: ""
        property string value: "—"
        property color valueColor: ThemeManager.contrast
        property color iconColor: ThemeManager.contrastDull
        property bool monospace: false

        Layout.fillWidth: true
        spacing: 10

        SvgIcon
        {
            Layout.alignment: Qt.AlignVCenter
            source: parent.iconSource
            size: 18
            color: parent.iconColor
        }

        StyledColumnLayout
        {
            Layout.fillWidth: true
            spacing: 1

            StyledText
            {
                Layout.fillWidth: true
                text: parent.parent.label
                font.pixelSize: 11
                font.weight: Font.Medium
                color: ThemeManager.contrastDull
            }

            StyledText
            {
                Layout.fillWidth: true
                text: parent.parent.value
                font.family: parent.parent.monospace ? ThemeManager.monoFont : ThemeManager.font
                font.pixelSize: 14
                font.weight: Font.DemiBold
                color: parent.parent.valueColor
            }
        }
    }

    //-----------------------------------------------------------------------
    // Confirmation Popup (Reset World / Delete Server)
    //-----------------------------------------------------------------------
    StyledPopup
    {
        id: confirmationPopup
        width: 420
        padding: ThemeManager.contentSpacingPx * 2
        closePolicy: Popup.CloseOnEscape

        property string action: ""
        readonly property bool isDelete: action === "delete"
        readonly property bool matches: confirmationField.text === root.server.name

        onOpened:
        {
            confirmationField.text = ""
            confirmationField.forceActiveFocus()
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
                    source: confirmationPopup.isDelete ? "../../rsc/icons/trash.svg" : "../../rsc/icons/refresh.svg"
                    size: 22
                    color: ThemeManager.bad
                }

                StyledText
                {
                    text: confirmationPopup.isDelete ? qsTr("Delete server?") : qsTr("Reset world?")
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
                    onClicked: confirmationPopup.close()
                }

                HorizontalSpacer {}

                StyledButton
                {
                    id: confirmButton
                    implicitWidth: 136
                    iconSize: 15
                    iconSource: confirmationPopup.isDelete ? "../../rsc/icons/trash.svg" : "../../rsc/icons/refresh.svg"
                    text: confirmationPopup.isDelete ? qsTr("Delete") : qsTr("Reset world")
                    enabled: confirmationPopup.matches
                    backgroundColor: ThemeManager.bad
                    backgroundColorHovered: ThemeManager.danger
                    borderColor: backgroundColor
                    onClicked:
                    {
                        if(!confirmationPopup.matches) return
                        if(confirmationPopup.isDelete)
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

    //-----------------------------------------------------------------------
    // Main Layout (Scrollable Bento Grid + Unified Sticky Save Bar)
    //-----------------------------------------------------------------------
    StyledColumnLayout
    {
        anchors.fill: parent
        spacing: ThemeManager.contentSpacingPx

        ScrollView
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: availableWidth

            StyledColumnLayout
            {
                width: parent.width
                spacing: ThemeManager.contentSpacingPx * 1.5

                //-----------------------------------------------------------
                // Row 1: Server List Preview + Overview
                //-----------------------------------------------------------
                GridLayout
                {
                    Layout.fillWidth: true
                    columns: root._wide ? 2 : 1
                    columnSpacing: ThemeManager.contentSpacingPx * 1.5
                    rowSpacing: ThemeManager.contentSpacingPx * 1.5

                    ContainerRect /* Server List Preview & Identity Card */
                    {
                        id: motdCard
                        objectName: "motdCard"
                        Layout.fillWidth: true
                        Layout.fillHeight: root._wide
                        Layout.preferredWidth: root._wide ? 7 : 1
                        implicitHeight: motdColumn.implicitHeight + ThemeManager.contentSpacingPx * 4

                        StyledColumnLayout
                        {
                            id: motdColumn
                            anchors.fill: parent
                            anchors.margins: ThemeManager.contentSpacingPx * 2
                            spacing: ThemeManager.contentSpacingPx * 1.5

                            StyledRowLayout
                            {
                                Layout.fillWidth: true
                                spacing: 8

                                SvgIcon
                                {
                                    source: "../../rsc/icons/window.svg"
                                    size: 18
                                    color: ThemeManager.contrastDull
                                }

                                StyledText
                                {
                                    text: qsTr("Server list")
                                    font.pixelSize: 16
                                    font.weight: Font.DemiBold
                                }
                            }

                            Separator {}

                            MotdPreview
                            {
                                motd: motdProperties.exists ? motdEditor.motd : qsTr("A Minecraft Server")
                                serverName: nameField.text.trim().length > 0 ? nameField.text.trim() : root.server.name
                                iconSource: root.server.iconPath
                                maxPlayers: motdProperties.count > 0 ? motdProperties.value("max-players") || "20" : "20"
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
                                    onAccepted: if(root._nameDirty && root._nameValid) root.saveAll()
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
                                    enabled: motdProperties.exists
                                    iconSize: 15
                                    iconSource: "../../rsc/icons/edit.svg"
                                    text: qsTr("MOTD")
                                    backgroundColor: root.motdExpanded ? ThemeManager.primaryFill : ThemeManager.surface2
                                    backgroundColorHovered: root.motdExpanded ? ThemeManager.primaryFill : ThemeManager.surface2
                                    borderColor: root.motdExpanded ? ThemeManager.primary0 : ThemeManager.surface3
                                    contentColor: root.motdExpanded ? ThemeManager.primary1 : ThemeManager.contrast
                                    onClicked: root.motdExpanded = !root.motdExpanded
                                    StyledToolTip
                                    {
                                        visible: parent.hovered
                                        text: motdProperties.exists ? qsTr("Edit MOTD") : qsTr("Start server once to edit MOTD")
                                    }
                                }
                            }

                            ExpandableSection
                            {
                                Layout.fillWidth: true
                                open: motdProperties.exists && root.motdExpanded

                                contentItem: MotdEditor
                                {
                                    id: motdEditor
                                    width: parent.width
                                    showPreview: false
                                    serverName: root.server.name
                                    iconSource: root.server.iconPath
                                    maxPlayers: motdProperties.count > 0 ? motdProperties.value("max-players") || "20" : "20"
                                    onEdited: (motd) => motdProperties.setValue("motd", motd)
                                }
                            }

                            VerticalSpacer { visible: root._wide }
                        }
                    }

                    ContainerRect /* Overview Card */
                    {
                        Layout.fillWidth: true
                        Layout.fillHeight: root._wide
                        Layout.preferredWidth: root._wide ? 5 : 1
                        implicitHeight: overviewColumn.implicitHeight + ThemeManager.contentSpacingPx * 4

                        StyledColumnLayout
                        {
                            id: overviewColumn
                            anchors.fill: parent
                            anchors.margins: ThemeManager.contentSpacingPx * 2
                            spacing: ThemeManager.contentSpacingPx * 1.5

                            StyledRowLayout
                            {
                                Layout.fillWidth: true
                                spacing: 8

                                SvgIcon
                                {
                                    source: "../../rsc/icons/home.svg"
                                    size: 18
                                    color: ThemeManager.contrastDull
                                }

                                StyledText
                                {
                                    text: qsTr("Overview")
                                    font.pixelSize: 16
                                    font.weight: Font.DemiBold
                                }
                            }

                            Separator {}

                            GridLayout
                            {
                                Layout.fillWidth: true
                                columns: 2
                                columnSpacing: ThemeManager.contentSpacingPx * 2
                                rowSpacing: ThemeManager.contentSpacingPx * 2

                                StatItem
                                {
                                    iconSource: "../../rsc/icons/gamepad.svg"
                                    label: qsTr("Gamemode")
                                    value: motdProperties.count > 0
                                           ? root.titleCase(motdProperties.value("gamemode"))
                                           : "—"
                                }

                                StatItem
                                {
                                    iconSource: "../../rsc/icons/sliders.svg"
                                    label: qsTr("Difficulty")
                                    value: motdProperties.count > 0
                                           ? root.titleCase(motdProperties.value("difficulty"))
                                           : "—"
                                }

                                StatItem
                                {
                                    iconSource: "../../rsc/icons/users.svg"
                                    label: qsTr("Max players")
                                    value: motdProperties.count > 0
                                           ? (motdProperties.value("max-players") || "20")
                                           : "—"
                                }

                                StatItem
                                {
                                    readonly property bool whitelistOn: motdProperties.count > 0
                                                                        && motdProperties.value("white-list") === "true"
                                    iconSource: "../../rsc/icons/shield.svg"
                                    iconColor: whitelistOn ? ThemeManager.good : ThemeManager.contrastDull
                                    label: qsTr("Whitelist")
                                    value: motdProperties.count > 0
                                           ? (whitelistOn ? qsTr("On") : qsTr("Off"))
                                           : "—"
                                    valueColor: whitelistOn ? ThemeManager.good : ThemeManager.contrastDull
                                }

                                StatItem
                                {
                                    iconSource: "../../rsc/icons/globe.svg"
                                    label: qsTr("World")
                                    value: motdProperties.count > 0
                                           ? (motdProperties.value("level-name") || "world")
                                           : "—"
                                    monospace: true
                                }

                                StatItem
                                {
                                    iconSource: "../../rsc/icons/calendar.svg"
                                    label: qsTr("Created")
                                    value: root.server.createdAt && !isNaN(root.server.createdAt.getTime())
                                           ? Qt.formatDate(root.server.createdAt, "MMM d, yyyy")
                                           : "—"
                                }
                            }

                            VerticalSpacer { visible: root._wide }
                        }
                    }
                }

                //-----------------------------------------------------------
                // Row 2: Java & Memory + Network & Access
                //-----------------------------------------------------------
                GridLayout
                {
                    Layout.fillWidth: true
                    columns: root._wide ? 2 : 1
                    columnSpacing: ThemeManager.contentSpacingPx * 1.5
                    rowSpacing: ThemeManager.contentSpacingPx * 1.5

                    ContainerRect /* Java & Memory Card */
                    {
                        id: javaCard
                        Layout.fillWidth: true
                        Layout.fillHeight: root._wide
                        Layout.preferredWidth: 1
                        implicitHeight: javaColumn.implicitHeight + ThemeManager.contentSpacingPx * 4

                        readonly property bool dirty: javaPicker.path !== root.server.javaBinary
                                                      || Number(xmsField.text) !== root.server.javaXms
                                                      || Number(xmxField.text) !== root.server.javaXmx
                                                      || argsField.text !== root.joinArgs(root.server.javaArgs)
                        readonly property bool valid: xmsField.acceptableInput && xmxField.acceptableInput
                                                      && Number(xmxField.text) >= Number(xmsField.text)
                        readonly property bool hasWarning: javaPicker._warning.length > 0
                                                           || javaPicker._rejection.length > 0

                        function syncSliderFromFields()
                        {
                            const minVal = Math.max(memSlider.from, Math.min(memSlider.to, Number(xmsField.text) || memSlider.from))
                            const maxVal = Math.max(minVal, Math.min(memSlider.to, Number(xmxField.text) || minVal))
                            memSlider.setValues(minVal, maxVal)
                        }

                        function restore()
                        {
                            javaPicker.path = root.server.javaBinary
                            xmsField.text = String(root.server.javaXms)
                            xmxField.text = String(root.server.javaXmx)
                            argsField.text = root.joinArgs(root.server.javaArgs)
                            syncSliderFromFields()
                        }

                        function applyPreset(maxMb)
                        {
                            xmxField.text = String(maxMb)
                            const curMin = Number(xmsField.text)
                            if(!isFinite(curMin) || curMin <= 0 || curMin > maxMb)
                                xmsField.text = String(Math.min(maxMb, Math.max(1024, Math.floor(maxMb / 2))))
                            syncSliderFromFields()
                        }

                        Component.onCompleted: restore()

                        StyledColumnLayout
                        {
                            id: javaColumn
                            anchors.fill: parent
                            anchors.margins: ThemeManager.contentSpacingPx * 2
                            spacing: ThemeManager.contentSpacingPx * 1.5

                            StyledRowLayout
                            {
                                Layout.fillWidth: true
                                spacing: 8

                                SvgIcon
                                {
                                    source: "../../rsc/icons/cpu.svg"
                                    size: 18
                                    color: ThemeManager.contrastDull
                                }

                                StyledText
                                {
                                    text: qsTr("Java & memory")
                                    font.pixelSize: 16
                                    font.weight: Font.DemiBold
                                }
                            }

                            Separator {}

                            StyledColumnLayout /* Runtime + Compatibility Badge */
                            {
                                Layout.fillWidth: true
                                spacing: 6

                                StyledRowLayout
                                {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    StyledText
                                    {
                                        text: qsTr("Runtime")
                                        font.pixelSize: 12
                                        color: ThemeManager.contrastDull
                                    }

                                    Rectangle
                                    {
                                        implicitWidth: compatLabel.implicitWidth + 14
                                        implicitHeight: 20
                                        radius: 10
                                        color: javaCard.hasWarning ? ThemeManager.warningFill : ThemeManager.goodFill

                                        StyledText
                                        {
                                            id: compatLabel
                                            anchors.centerIn: parent
                                            font.pixelSize: 11
                                            text: javaCard.hasWarning ? qsTr("Check runtime") : qsTr("Compatible")
                                            color: javaCard.hasWarning ? ThemeManager.warning : ThemeManager.good
                                        }
                                    }

                                    HorizontalSpacer {}
                                }

                                JavaRuntimePicker
                                {
                                    id: javaPicker
                                    objectName: "serverJavaRuntime"
                                    Layout.fillWidth: true
                                    minecraftVersion: root.server.versionInfo.version
                                }
                            }

                            StyledColumnLayout /* Memory Allocation Slider + Presets */
                            {
                                Layout.fillWidth: true
                                spacing: ThemeManager.contentSpacingPx

                                StyledRowLayout
                                {
                                    Layout.fillWidth: true

                                    StyledText
                                    {
                                        text: qsTr("Memory")
                                        font.pixelSize: 12
                                        color: ThemeManager.contrastDull

                                        HoverHandler { id: memoryLabelHover }

                                        StyledToolTip
                                        {
                                            visible: memoryLabelHover.hovered
                                            text: qsTr("Java heap size (-Xms / -Xmx)")
                                        }
                                    }

                                    HorizontalSpacer {}

                                    Repeater
                                    {
                                        model: [2048, 4096, 6144, 8192]

                                        StyledButton
                                        {
                                            required property int modelData
                                            readonly property bool selected: Number(xmxField.text) === modelData

                                            implicitWidth: 46
                                            implicitHeight: 26
                                            radius: 8
                                            secondary: true
                                            text: (modelData / 1024) + "G"
                                            backgroundColor: selected ? ThemeManager.primaryFill : ThemeManager.surface2
                                            backgroundColorHovered: selected ? ThemeManager.primaryFill : ThemeManager.surface3
                                            borderColor: selected ? ThemeManager.primary0 : ThemeManager.surface3
                                            contentColor: selected ? ThemeManager.primary1 : ThemeManager.contrast
                                            onClicked: javaCard.applyPreset(modelData)
                                        }
                                    }
                                }

                                RangeSlider /* Draggable Min / Max Memory Slider */
                                {
                                    id: memSlider
                                    Layout.fillWidth: true
                                    implicitHeight: 24
                                    from: 512
                                    to: Math.max(16384, Number(xmxField.text) || 4096)
                                    stepSize: 512
                                    snapMode: RangeSlider.SnapAlways

                                    first.onMoved: xmsField.text = String(Math.round(first.value))
                                    second.onMoved: xmxField.text = String(Math.round(second.value))

                                    background: Rectangle
                                    {
                                        x: memSlider.leftPadding
                                        y: memSlider.topPadding + memSlider.availableHeight / 2 - height / 2
                                        width: memSlider.availableWidth
                                        height: 6
                                        radius: 3
                                        color: ThemeManager.surface2

                                        Rectangle /* Active range fill */
                                        {
                                            x: memSlider.first.visualPosition * parent.width
                                            width: Math.max(0, (memSlider.second.visualPosition - memSlider.first.visualPosition) * parent.width)
                                            height: parent.height
                                            radius: 3
                                            color: javaCard.valid ? ThemeManager.primary0 : ThemeManager.bad
                                        }
                                    }

                                    first.handle: Rectangle
                                    {
                                        x: memSlider.leftPadding + memSlider.first.visualPosition * (memSlider.availableWidth - width)
                                        y: memSlider.topPadding + memSlider.availableHeight / 2 - height / 2
                                        width: 18
                                        height: 18
                                        radius: 9
                                        color: memSlider.first.pressed ? ThemeManager.primary0 : ThemeManager.surface2
                                        border.color: ThemeManager.primary0
                                        border.width: 2

                                        StyledToolTip
                                        {
                                            visible: memSlider.first.pressed || memSlider.first.hovered
                                            text: qsTr("Min: %1 MB").arg(Math.round(memSlider.first.value))
                                        }
                                    }

                                    second.handle: Rectangle
                                    {
                                        x: memSlider.leftPadding + memSlider.second.visualPosition * (memSlider.availableWidth - width)
                                        y: memSlider.topPadding + memSlider.availableHeight / 2 - height / 2
                                        width: 18
                                        height: 18
                                        radius: 9
                                        color: memSlider.second.pressed ? ThemeManager.primary0 : ThemeManager.surface2
                                        border.color: ThemeManager.primary0
                                        border.width: 2

                                        StyledToolTip
                                        {
                                            visible: memSlider.second.pressed || memSlider.second.hovered
                                            text: qsTr("Max: %1 MB").arg(Math.round(memSlider.second.value))
                                        }
                                    }
                                }

                                StyledRowLayout /* Min / Max MB Fields */
                                {
                                    Layout.fillWidth: true
                                    spacing: ThemeManager.contentSpacingPx

                                    StyledColumnLayout
                                    {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        StyledText { text: qsTr("Min (MB)"); font.pixelSize: 11; color: ThemeManager.contrastDull }
                                        StyledTextField
                                        {
                                            id: xmsField
                                            Layout.fillWidth: true
                                            placeholderText: "1024"
                                            validator: IntValidator { bottom: 1 }
                                            onTextChanged: if(!memSlider.first.pressed && acceptableInput) javaCard.syncSliderFromFields()
                                        }
                                    }

                                    StyledColumnLayout
                                    {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        StyledText { text: qsTr("Max (MB)"); font.pixelSize: 11; color: ThemeManager.contrastDull }
                                        StyledTextField
                                        {
                                            id: xmxField
                                            Layout.fillWidth: true
                                            placeholderText: "4096"
                                            validator: IntValidator { bottom: 1 }
                                            onTextChanged: if(!memSlider.second.pressed && acceptableInput) javaCard.syncSliderFromFields()
                                        }
                                    }
                                }
                            }

                            StyledColumnLayout /* Persistent JVM Arguments */
                            {
                                Layout.fillWidth: true
                                spacing: 4

                                StyledRowLayout
                                {
                                    spacing: 6

                                    HoverHandler { id: jvmArgsHover }

                                    SvgIcon
                                    {
                                        source: "../../rsc/icons/tune.svg"
                                        size: 14
                                        color: ThemeManager.contrastDull
                                    }

                                    StyledText
                                    {
                                        text: qsTr("JVM arguments")
                                        font.pixelSize: 12
                                        color: ThemeManager.contrastDull
                                    }

                                    StyledToolTip
                                    {
                                        visible: jvmArgsHover.hovered
                                        text: qsTr("Extra Java flags applied on every start")
                                    }
                                }

                                StyledTextField
                                {
                                    id: argsField
                                    Layout.fillWidth: true
                                    placeholderText: "-XX:+UseG1GC"
                                }
                            }

                            VerticalSpacer { visible: root._wide }
                        }
                    }

                    ContainerRect /* Network & Access Card */
                    {
                        Layout.fillWidth: true
                        Layout.fillHeight: root._wide
                        Layout.preferredWidth: 1
                        implicitHeight: networkColumn.implicitHeight + ThemeManager.contentSpacingPx * 4

                        StyledColumnLayout
                        {
                            id: networkColumn
                            anchors.fill: parent
                            anchors.margins: ThemeManager.contentSpacingPx * 2
                            spacing: ThemeManager.contentSpacingPx * 1.5

                            StyledRowLayout
                            {
                                Layout.fillWidth: true
                                spacing: 8

                                SvgIcon
                                {
                                    source: "../../rsc/icons/globe.svg"
                                    size: 18
                                    color: ThemeManager.contrastDull
                                }

                                StyledText
                                {
                                    text: qsTr("Network & access")
                                    font.pixelSize: 16
                                    font.weight: Font.DemiBold
                                }

                                HorizontalSpacer {}

                                Rectangle
                                {
                                    implicitWidth: upnpBadge.implicitWidth + 16
                                    implicitHeight: 22
                                    radius: 11
                                    color: root.upnpMapped ? ThemeManager.goodFill : ThemeManager.surface2

                                    StyledText
                                    {
                                        id: upnpBadge
                                        anchors.centerIn: parent
                                        font.pixelSize: 11
                                        text: root.upnpMapped ? qsTr("Port Forwarded") : qsTr("LAN Only")
                                        color: root.upnpMapped ? ThemeManager.good : ThemeManager.contrastDull
                                    }
                                }
                            }

                            Separator {}

                            GridLayout /* Flat Icon Stats matching Overview */
                            {
                                Layout.fillWidth: true
                                columns: 2
                                columnSpacing: ThemeManager.contentSpacingPx * 2
                                rowSpacing: ThemeManager.contentSpacingPx

                                StatItem
                                {
                                    readonly property int port: ServerManager.serverPort(root.server.id)
                                    iconSource: "../../rsc/icons/plug.svg"
                                    label: qsTr("Port")
                                    value: port > 0 ? String(port) : "—"
                                    monospace: port > 0
                                }

                                StatItem
                                {
                                    readonly property bool offlineMode: motdProperties.count > 0
                                                                        && motdProperties.value("online-mode") === "false"
                                    iconSource: "../../rsc/icons/lock.svg"
                                    iconColor: motdProperties.count > 0
                                               ? (offlineMode ? ThemeManager.warning : ThemeManager.good)
                                               : ThemeManager.contrastDull
                                    label: qsTr("Online mode")
                                    value: motdProperties.count > 0
                                           ? (offlineMode ? qsTr("Offline") : qsTr("Verified"))
                                           : "—"
                                    valueColor: motdProperties.count > 0
                                                ? (offlineMode ? ThemeManager.warning : ThemeManager.good)
                                                : ThemeManager.contrastDull
                                }
                            }

                            Separator {}

                            StyledColumnLayout /* Auto Port Forward Action */
                            {
                                Layout.fillWidth: true
                                spacing: ThemeManager.contentSpacingPx

                                StyledButton
                                {
                                    Layout.fillWidth: true
                                    iconSize: 16
                                    iconSource: "../../rsc/icons/globe.svg"
                                    text: root.upnpBusy ? qsTr("Working…")
                                          : root.upnpMapped ? qsTr("Disable Port Forward") : qsTr("Auto Port Forward")
                                    enabled: !root.upnpBusy && ServerManager.serverPort(root.server.id) > 0
                                    secondary: root.upnpMapped
                                    onClicked:
                                    {
                                        if(root.upnpMapped) ServerManager.removeUpnpRule(root.server.id)
                                        else ServerManager.addUpnpRule(root.server.id)
                                    }

                                    StyledToolTip
                                    {
                                        visible: parent.hovered
                                        text: qsTr("Lets players outside your network join (UPnP)")
                                    }
                                }
                            }

                            VerticalSpacer { visible: root._wide }

                            Separator {}

                            StyledRowLayout /* Flat Share Address Row */
                            {
                                Layout.fillWidth: true
                                spacing: ThemeManager.contentSpacingPx

                                StyledColumnLayout
                                {
                                    Layout.fillWidth: true
                                    spacing: 1

                                    StyledText
                                    {
                                        text: qsTr("Address")
                                        font.pixelSize: 11
                                        color: ThemeManager.contrastDull
                                    }

                                    StyledText
                                    {
                                        Layout.fillWidth: true
                                        font.family: root.shareAddress.length > 0 ? ThemeManager.monoFont : ThemeManager.font
                                        font.pixelSize: 14
                                        font.weight: Font.DemiBold
                                        text: root.shareAddress.length > 0 ? root.shareAddress : qsTr("Unavailable")
                                        color: root.shareAddress.length > 0 ? ThemeManager.contrast : ThemeManager.contrastDull
                                    }
                                }

                                StyledButton
                                {
                                    implicitWidth: ThemeManager.fieldHeightPx
                                    secondary: true
                                    enabled: root.shareAddress.length > 0
                                    iconSize: 16
                                    iconSource: root.shareCopied ? "../../rsc/icons/check.svg" : "../../rsc/icons/copy.svg"
                                    contentColor: root.shareCopied ? ThemeManager.good : ThemeManager.contrast
                                    contentColorHovered: contentColor
                                    onClicked:
                                    {
                                        root.shareCopied = ServerManager.copyServerAddress(root.server.id)
                                        if(root.shareCopied) shareCopiedTimer.restart()
                                    }

                                    StyledToolTip
                                    {
                                        visible: parent.hovered || root.shareCopied
                                        text: root.shareCopied ? qsTr("Copied") : qsTr("Copy address")
                                    }
                                }
                            }
                        }
                    }
                }

                //-----------------------------------------------------------
                // Row 3: Compact Danger Zone Strip
                //-----------------------------------------------------------
                Rectangle
                {
                    Layout.fillWidth: true
                    implicitHeight: dangerRow.implicitHeight + ThemeManager.contentSpacingPx * 3
                    radius: ThemeManager.outerRadiusPx
                    color: ThemeManager.badFill
                    border.color: Qt.rgba(ThemeManager.bad.r, ThemeManager.bad.g, ThemeManager.bad.b, 0.45)
                    border.width: ThemeManager.borderWidthPx

                    StyledRowLayout
                    {
                        id: dangerRow
                        anchors.fill: parent
                        anchors.leftMargin: ThemeManager.contentSpacingPx * 2
                        anchors.rightMargin: ThemeManager.contentSpacingPx * 2
                        anchors.topMargin: ThemeManager.contentSpacingPx * 1.5
                        anchors.bottomMargin: ThemeManager.contentSpacingPx * 1.5
                        spacing: ThemeManager.contentSpacingPx * 1.25

                        SvgIcon
                        {
                            source: "../../rsc/icons/alert.svg"
                            size: 18
                            color: ThemeManager.bad
                        }

                        StyledText
                        {
                            text: qsTr("Danger zone")
                            color: ThemeManager.bad
                            font.pixelSize: 15
                            font.weight: Font.DemiBold
                        }

                        HorizontalSpacer {}

                        StyledButton
                        {
                            implicitWidth: 130
                            iconSize: 15
                            iconSource: "../../rsc/icons/refresh.svg"
                            text: qsTr("Reset world")
                            secondary: true
                            enabled: !root._serverRunning
                            backgroundColor: ThemeManager.surface1
                            backgroundColorHovered: ThemeManager.badFill
                            borderColor: ThemeManager.bad
                            borderColorHovered: ThemeManager.danger
                            contentColor: ThemeManager.bad
                            contentColorHovered: ThemeManager.contrast
                            onClicked:
                            {
                                confirmationPopup.action = "reset"
                                confirmationPopup.open()
                            }

                            StyledToolTip
                            {
                                visible: parent.hovered && root._serverRunning
                                text: qsTr("Stop server first")
                            }
                        }

                        StyledButton
                        {
                            implicitWidth: 138
                            iconSize: 15
                            iconSource: "../../rsc/icons/trash.svg"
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

                Item { implicitHeight: ThemeManager.contentSpacingPx }
            }
        }

        //-------------------------------------------------------------------
        // Unified Sticky Save Bar (visible only when changes are pending)
        //-------------------------------------------------------------------
        Rectangle
        {
            id: saveBar
            Layout.fillWidth: true
            visible: root._hasUnsavedChanges || motdProperties.errorText.length > 0
            implicitHeight: visible ? saveBarRow.implicitHeight + ThemeManager.contentSpacingPx * 2 : 0
            radius: ThemeManager.outerRadiusPx
            color: ThemeManager.surface1
            border.color: (!root._canSaveAll || motdProperties.errorText.length > 0)
                          ? ThemeManager.bad : ThemeManager.primary0
            border.width: ThemeManager.borderWidthPx

            StyledRowLayout
            {
                id: saveBarRow
                anchors.fill: parent
                anchors.leftMargin: ThemeManager.contentSpacingPx * 2
                anchors.rightMargin: ThemeManager.contentSpacingPx * 1.5
                anchors.topMargin: ThemeManager.contentSpacingPx
                anchors.bottomMargin: ThemeManager.contentSpacingPx
                spacing: ThemeManager.contentSpacingPx * 1.25

                Rectangle
                {
                    width: 8
                    height: 8
                    radius: 4
                    color: (!root._canSaveAll || motdProperties.errorText.length > 0)
                           ? ThemeManager.bad : ThemeManager.primary0
                }

                StyledText
                {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    color: (!root._canSaveAll || motdProperties.errorText.length > 0)
                           ? ThemeManager.bad : ThemeManager.contrast
                    text: (root._nameDirty && !root._nameValid) ? qsTr("Name is empty or taken.")
                          : !javaCard.valid ? qsTr("Max memory must be ≥ min.")
                          : motdProperties.errorText.length > 0 ? motdProperties.errorText
                          : root._dirtySummary
                }

                StyledButton
                {
                    implicitWidth: 100
                    iconSize: 15
                    iconSource: "../../rsc/icons/undo.svg"
                    text: qsTr("Revert")
                    secondary: true
                    enabled: root._hasUnsavedChanges
                    onClicked: root.revertAll()
                }

                StyledButton
                {
                    implicitWidth: 100
                    iconSize: 15
                    iconSource: "../../rsc/icons/check.svg"
                    text: qsTr("Save")
                    enabled: root._hasUnsavedChanges && root._canSaveAll
                    onClicked: root.saveAll()
                }
            }
        }
    }
}
