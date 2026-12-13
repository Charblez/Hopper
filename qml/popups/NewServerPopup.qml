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
    readonly property bool _valid: _nameValid && _versionValid && _advancedValid

    readonly property bool _advancedValid: !(javaRamContainer.xmsEmpty
                                             || javaRamContainer.xmxEmpty
                                             || javaRamContainer.xmsGreater
                                             || javaRamContainer.xmxLess)

    readonly property bool _resettable: serverNameTF.text.length > 0
                                       || _iconUrl !== ""
                                       || +javaXmsTF.text !== _defaultsSettings.javaXms
                                       || +javaXmxTF.text !== _defaultsSettings.javaXmx
                                       || javaArgsTF.text !== _defaultsSettings.javaArgs
                                       || javaPicker.path !== _defaultsSettings.javaBinary

    readonly property bool _nameValid: !ServerManager.serverListModel.containsName(serverNameTF.text)
                                       && serverNameTF.text !== ""

    readonly property bool _versionValid: versionCombo.currentIndex >= 0

    //Layout properties
    property bool _advancedSectionOpen: false

    //creation properties
    property string _iconUrl: ""
    property int _flavor: FlavorInfo.VANILLA
    readonly property string _version: versionCombo.currentValue ? versionCombo.currentValue.version : ""
    readonly property string _secondaryName: VersionManifestManager.flavors[_flavorIndex()]
                                              ? VersionManifestManager.flavors[_flavorIndex()].secondaryName : ""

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
        javaPicker.path = _defaultsSettings.javaBinary
        _iconUrl = ""
    }

    function setFlavor(flavor)
    {
        VersionManifestManager.selectVersionList(flavor)
        _flavor = flavor
        if(_secondaryName.length > 0) flavorOptionsSection.label = _secondaryName
        versionCombo.currentIndex = versionCombo.count > 0 ? 0 : -1
        versionCombo._activeValue = versionCombo.currentValue
        selectSecondaries()
    }

    function selectSecondaries()
    {
        VersionManifestManager.selectSecondaries(_flavor, _version)
        secondaryCombo.currentIndex = 0
    }

    function _flavorIndex()
    {
        const flavors = VersionManifestManager.flavors
        for(let i = 0; i < flavors.length; ++i)
            if(flavors[i].flavor === _flavor) return i
        return -1
    }

    function createServer()
    {
        if(!_valid) return

        //"Latest" (index 0) leaves the choice to the installer
        const secondary = secondaryCombo.currentIndex > 0 ? secondaryCombo.currentText : ""
        const usesBuild = _flavor === FlavorInfo.PAPER || _flavor === FlavorInfo.PURPUR

        ServerManager.createServer(serverNameTF.text,
                                   versionCombo.currentValue,
                                   _flavor,
                                   usesBuild && secondary.length > 0 ? Number(secondary) : -1,
                                   usesBuild ? "" : secondary,
                                   "",
                                   _iconUrl,
                                   javaXmsTF.text,
                                   javaXmxTF.text,
                                   javaArgsTF.text,
                                   javaPicker.path)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    width: 600
    padding: 16
    //Pick up defaults changed in Settings since the last open
    onAboutToShow: reset()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Component.onCompleted: reset()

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

            Repeater
            {
                model: VersionManifestManager.flavors

                FlavorRadioButton
                {
                    required property var modelData
                    objectName: "flavorButton" + modelData.flavorString
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: modelData.flavorString
                    checked: root._flavor === modelData.flavor
                    ButtonGroup.group: flavorButtonGroup
                    onClicked: root.setFlavor(modelData.flavor)
                }
            }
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
                id: snapshotsText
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
                objectName: "newServerVersionCombo"
                Layout.fillWidth: true

                valueRole: "versionInfo"
                onCurrentValueChanged: root.selectSecondaries()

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

                StyledText /* Empty State */
                {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.leftMargin: versionCombo.leftPadding
                    visible: versionCombo.count === 0
                    color: ThemeManager.contrastDull
                    text: qsTr("No versions yet. Hopper downloads the list when it's online.")
                }
            }
        }

        ExpandableSection /* Flavor Options, open while the flavor has any */
        {
            id: flavorOptionsSection
            objectName: "newServerFlavorOptions"
            Layout.fillWidth: true
            open: root._secondaryName.length > 0

            //Set from setFlavor, so the label stays while the section collapses
            property string label: ""

            contentItem: StyledColumnLayout
            {
                anchors.left: parent.left
                anchors.right: parent.right

                StyledRowLayout /* Build/Loader Combo */
                {
                    Layout.fillWidth: true

                    StyledText
                    {
                        Layout.preferredWidth: showSnapshotsCB.width + snapshotsText.width + ThemeManager.contentSpacingPx
                        text: flavorOptionsSection.label
                    }

                    StyledCombo
                    {
                        id: secondaryCombo
                        objectName: "newServerSecondaryCombo"
                        Layout.fillWidth: true
                        enabled: !VersionManifestManager.secondariesLoading
                        model: [qsTr("Latest")].concat(VersionManifestManager.secondaries)

                        selectedDelegate: StyledText
                        {
                            verticalAlignment: Text.AlignVCenter
                            text: VersionManifestManager.secondariesLoading ? qsTr("Loading…") : secondaryCombo.currentText
                        }

                        delegate: StyledComboItem
                        {
                            required property string modelData
                            required property int index
                            text: modelData
                            detail: index === 0 && VersionManifestManager.secondaries.length > 0
                                    ? VersionManifestManager.secondaries[0] : ""
                            selected: secondaryCombo.currentIndex === index
                        }
                    }
                }

                StyledText /* Build/Loader Error */
                {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font.pixelSize: 12
                    color: ThemeManager.warning
                    text: VersionManifestManager.secondariesError.length > 0
                          ? qsTr("Couldn't load choices; the latest will be installed.") : ""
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

                StyledText
                {
                    text: "Runtime"
                }

                JavaRuntimePicker
                {
                    id: javaPicker
                    Layout.fillWidth: true
                    minecraftVersion: root._version
                }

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
                            objectName: "newServerMaxRam"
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
                    placeholderText: "No Args"
                    text: _defaultsSettings.javaArgs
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
