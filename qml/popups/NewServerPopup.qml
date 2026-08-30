//---------------------------------------------------------------------------
// Filename: NewServerPopup.qml
// Author: Charles Bassani
// Description: Handles the creation of new servers
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts
import QtQuick.Dialogs

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledPopup
{
    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------

    //Validations
    readonly property bool _valid: _nameValid && _advancedValid

    readonly property bool _advancedValid: !(javaRamContainer.xmsEmpty
                                             || javaRamContainer.xmsEmpty
                                             || javaRamContainer.xmsGreater
                                             || javaRamContainer.xmxLess)

    readonly property bool _resettable: serverNameTF.text.length > 0
                                       || _iconUrl !== ""
                                       || +javaXmsTF.text !== _defaultsSettings.javaXms
                                       || +javaXmxTF.text !== _defaultsSettings.javaXmx
                                       || javaArgsTF.text.length > 0

    readonly property bool _nameValid: !ServerManager.serverListModel.containsName(serverNameTF.text)
                                       && serverNameTF.text !== ""

    //Layout properties
    property bool _advancedSectionOpen: false

    //creation properties
    property string _iconUrl: ""
    property int _flavor: FlavorInfo.VANILLA
    property int _build: -1
    property string _loader: ""
    property string _installer: ""

    //Defaults
    readonly property DefaultsSettings _defaultsSettings: SettingsManager.defaultsSettings

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function reset()
    {
        setFlavor(FlavorInfo.VANILLA)
        _advancedSectionOpen = false
        serverNameTF.text = ""
        javaArgsTF.text = _defaultsSettings.javaArgs
        javaXmsTF.text = _defaultsSettings.javaXms
        javaXmxTF.text = _defaultsSettings.javaXmx
        _iconUrl = ""
    }

    function setFlavor(flavor)
    {
        VersionManifestManager.selectVersionList(flavor)
        _flavor = flavor
        versionCombo.currentIndex = 0
    }

    function createServer()
    {
        if(!_valid) return

        ServerManager.createServer(serverNameTF.text,
                                   versionCombo.currentValue,
                                   _flavor,
                                   _build,
                                   _loader,
                                   _installer,
                                   _iconUrl,
                                   javaXmsTF.text,
                                   javaXmxTF.text,
                                   javaArgsTF.text.split(" "),
                                   "java") //to fix later when adding java detection
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    width: 600
    padding: 16
    onClosed: reset()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Component.onCompleted: vanillaRadioButton.click()

    FileDialog /* Server Icon Dialog */
    {
        id: serverIconDialog

        fileMode: FileDialog.OpenFile
        nameFilters: ["Image files (*.png *.jpg *jpeg *.bmp)"]
        onAccepted: _iconUrl = selectedFile
    }

    //-------------------------------------------------------------------
    // Main Content
    //-------------------------------------------------------------------
    StyledColumnLayout
    {
        anchors.fill: parent

        SectionHeader
        {
            text: "Create Server"
            font.pixelSize: 20
            leftBarOn: false
            rightBarOn: false
        }

        StyledRowLayout
        {
            ServerIcon /* Server Icon */
            {
                Layout.preferredHeight: serverNameColumn.implicitHeight
                Layout.preferredWidth: serverNameColumn.implicitHeight
                font.pixelSize: 24

                borderWidth: 2
                blur: iconHoverHandler.hovered

                serverName: serverNameTF.text
                source: _iconUrl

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
                    opacity: (root._iconUrl !== "" && iconHoverHandler.hovered) ? 1.0 : 0.0

                    onClicked: root._iconUrl = ""

                    Behavior on opacity { StyledNumberAnimation {} }
                }
            }

            StyledColumnLayout /* Server Name & Change Icon Button & Reset Button */
            {
                id: serverNameColumn

                StyledText /* Server Name Text */
                {
                    text: _nameValid ? "Server Name"
                          : serverNameTF.text === "" ? "Server Name Empty"
                          : "Server Name Taken"
                    color: _nameValid ? ThemeManager.contrast : ThemeManager.bad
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
                        enabled: root._resettable
                        secondary: true
                        onClicked: reset()
                    }
                }
            }
        }

        SectionHeader { text: "Flavor" }

        StyledRowLayout /* Flavor Radio Buttons */
        {
            Layout.fillWidth: true

            ButtonGroup { id: flavorButtonGroup }

            HorizontalSpacer {}

            FlavorRadioButton
            {
                id: vanillaRadioButton
                text: "Vanilla"
                ButtonGroup.group: flavorButtonGroup
                onClicked: setFlavor(FlavorInfo.VANILLA)
            }

            HorizontalSpacer {}
        }

        SectionHeader { text: "Version" }

        StyledRowLayout /* Snapshots CheckBox & Version Combo */
        {
            Layout.fillWidth: true

            StyledCheckBox /* Snapshots CheckBox */
            {
                id: showSnapshotsCB
            }

            StyledText
            {
                text: "Snapshots"
            }

            VersionListFilterProxyModel /* Version List Filter Model */
            {
                id: versionListFilterProxyModel
                sourceModel: VersionManifestManager.versionListModel
                showSnapshots: showSnapshotsCB.checked
            }

            StyledCombo /* Version Combo */
            {
                id: versionCombo
                Layout.fillWidth: true

                valueRole: "versionInfo"

                selectedDelegate: VersionComboItem
                {
                    versionInfo: versionCombo.currentValue
                    backgroundColor: "transparent"
                }

                model: versionListFilterProxyModel
                delegate: ItemDelegate
                {
                    id: versionComboDelegateRoot
                    required property VersionInfo versionInfo
                    required property int index

                    width: ListView.view.width

                    background: null
                    padding: 0
                    topPadding: 0
                    bottomPadding: 0
                    leftPadding: 0
                    rightPadding: 0

                    hoverEnabled: false

                    contentItem: VersionComboItem
                    {
                        versionInfo: versionComboDelegateRoot.versionInfo
                        implicitHeight: ThemeManager.fieldHeightPx
                        hovered: hoverHandler.hovered
                        selected: versionCombo.currentIndex === versionComboDelegateRoot.index
                    }

                    HoverHandler
                    {
                        id: hoverHandler
                    }
                }
            }
        }

        ExpandableSection /* Advanced */
        {
            id: advancedSection
            Layout.fillWidth: true
            open: _advancedSectionOpen

            contentItem: ColumnLayout
            {
                anchors.fill: parent
                spacing: ThemeManager.contentSpacingPx

                SectionHeader { text: "Java" }

                StyledRowLayout /* Min & Max RAM */
                {
                    id: javaRamContainer
                    Layout.fillWidth: true

                    readonly property bool xmsEmpty: javaXmsTF.text.length === 0
                    readonly property bool xmxEmpty: javaXmxTF.text.length === 0
                    readonly property bool xmsGreater: +javaXmsTF.text > +javaXmxTF.text
                    readonly property bool xmxLess: +javaXmxTF.text < +javaXmsTF.text

                    StyledColumnLayout /* Min RAM */
                    {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1

                        StyledText
                        {
                            text: javaRamContainer.xmsEmpty ? "Min RAM (MB) Empty"
                                                            : javaRamContainer.xmsGreater ? "Higher than Max RAM"
                                                            : "Min RAM (MB)"
                            color: javaRamContainer.xmsEmpty || javaRamContainer.xmsGreater ? ThemeManager.bad : ThemeManager.contrast
                        }

                        StyledTextField
                        {
                            id: javaXmsTF
                            Layout.fillWidth: true
                            text: _defaultsSettings.javaXms
                            placeholderText: "Min"

                            validator: IntValidator
                            {
                                bottom: 1
                                top: 2147483647
                            }
                        }
                    }

                    StyledColumnLayout /* Max RAM */
                    {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1

                        StyledText
                        {
                            text: javaRamContainer.xmxEmpty ? "Max RAM (MB) Empty"
                                                            : javaRamContainer.xmsGreater ? "Lower than Min RAM"
                                                            : "Max RAM (MB)"
                            color: javaRamContainer.xmxEmpty || javaRamContainer.xmxLess ? ThemeManager.bad : ThemeManager.contrast
                        }

                        StyledTextField
                        {
                            id: javaXmxTF
                            Layout.fillWidth: true
                            text: _defaultsSettings.javaXmx
                            placeholderText: "Max"

                            validator: IntValidator
                            {
                                bottom: 1
                                top: 2147483647
                            }
                        }
                    }    
                }

                /* JVM Args */
                StyledText
                {
                    text: "Custom JVM Args"
                }

                StyledTextField
                {
                    id: javaArgsTF
                    Layout.fillWidth: true
                    placeholderText: "Args"
                    text:
                    {
                        let ret = ""
                        let args = _defaultsSettings.javaArgs
                        for(let i = 0; i < args.count; ++i)
                        {
                            ret += args[i]
                            ret += ' '
                        }
                        return ret
                    }

                    validator: RegularExpressionValidator
                    {
                        regularExpression: /^[^\\/:*?"<>|]+$/
                    }
                }
            }
        }

        StyledRowLayout /* Create Button & Advanced Toggle & Creat Button */
        {
            //-------------------------------------------------------------------
            // Cancel Button
            //-------------------------------------------------------------------
            StyledButton
            {
                text: "Cancel"
                secondary: true

                onClicked: root.close()
            }

            HorizontalSpacer {}

            //-------------------------------------------------------------------
            // Advanced CheckBox
            //-------------------------------------------------------------------
            StyledCheckBox
            {
                onClicked: _advancedSectionOpen = checked
                checked: _advancedSectionOpen
            }

            StyledText
            {
                text: "Advanced"
            }

            //-------------------------------------------------------------------
            // Create Button
            //-------------------------------------------------------------------
            StyledButton
            {
                text: "Create"
                enabled: _valid

                onClicked:
                {
                    root.createServer()
                    root.close()
                }
            }
        }
    }
}
