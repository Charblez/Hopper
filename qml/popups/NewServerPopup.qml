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

    FileDialog
    {
        id: serverIconDialog

        fileMode: FileDialog.OpenFile
        nameFilters: ["Image files (*.png *.jpg *jpeg *.bmp)"]
        onAccepted: _iconUrl = selectedFile
    }

    ColumnLayout
    {
        spacing: ThemeManager.contentSpacingPx
        anchors.fill: parent

        //-------------------------------------------------------------------
        // Visual Information
        //-------------------------------------------------------------------
        SectionHeader
        {
            text: "Create Server"
            font.pixelSize: 20
            leftBarOn: false
            rightBarOn: false
        }

        RowLayout
        {
            spacing: ThemeManager.contentSpacingPx

            ServerIcon
            {
                Layout.preferredHeight: serverNameColumn.implicitHeight
                Layout.preferredWidth: serverNameColumn.implicitHeight
                font.pixelSize: 24

                borderWidth: 2
                blur: iconHoverHandler.hovered

                HoverHandler
                {
                    id: iconHoverHandler
                }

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
                    onClicked: root._iconUrl = ""

                    enabled: opacity > 0
                    opacity: (root._iconUrl !== "" && iconHoverHandler.hovered) ? 1.0 : 0.0


                    Behavior on opacity
                    {
                        NumberAnimation
                        {
                            duration: ThemeManager.transitionTime
                            easing.type: Easing.OutCubic
                        }
                    }
                }

                serverName: serverNameTF.text
                url: _iconUrl
            }

            ColumnLayout
            {
                id: serverNameColumn
                spacing: ThemeManager.contentSpacingPx

                Text
                {
                    text: _nameValid ? "Server Name"
                          : serverNameTF.text === "" ? "Server Name Empty"
                          : "Server Name Taken"
                    color: _nameValid ? ThemeManager.contrast : ThemeManager.bad
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }

                StyledTextField
                {
                    id: serverNameTF
                    Layout.fillWidth: true
                    placeholderText: "My World"

                    validator: RegularExpressionValidator
                    {
                        regularExpression: /^[^\\/:*?"<>|]+$/
                    }
                }

                RowLayout
                {
                    StyledButton
                    {
                        text: "Change Icon"
                        Layout.preferredWidth: 120
                        onClicked: serverIconDialog.open()
                    }

                    HorizontalSpacer {}

                    StyledButton
                    {
                        text: "Reset"
                        enabled: root._resettable
                        Layout.preferredWidth: 120
                        onClicked: reset()
                    }
                }
            }
        }

        //-------------------------------------------------------------------
        // Flavor Information
        //-------------------------------------------------------------------
        SectionHeader { text: "Flavor" }

        RowLayout
        {
            Layout.fillWidth: true
            spacing: ThemeManager.contentSpacingPx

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

        //-------------------------------------------------------------------
        // Version Information
        //-------------------------------------------------------------------
        SectionHeader { text: "Version" }

        RowLayout
        {
            Layout.fillWidth: true
            spacing: ThemeManager.contentSpacingPx

            StyledCheckBox
            {
                onClicked: versionListFilterProxyModel.showSnapshots = checked
            }

            Text
            {
                text: "Snapshots"
                font.family: ThemeManager.font
                font.weight: Font.DemiBold
                color: ThemeManager.contrast
            }

            VersionListFilterProxyModel
            {
                id: versionListFilterProxyModel
                sourceModel: VersionManifestManager.versionListModel
            }

            StyledCombo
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

        //-------------------------------------------------------------------
        // Advanced Information
        //-------------------------------------------------------------------
        ExpandableSection
        {
            id: advancedSection
            Layout.fillWidth: true
            open: false

            contentItem: ColumnLayout
            {
                anchors.fill: parent
                spacing: ThemeManager.contentSpacingPx

                SectionHeader { text: "Java" }

                Text
                {
                    text: "Custom JVM Args"
                    font.family: ThemeManager.font
                    font.weight: Font.DemiBold
                    color: ThemeManager.contrast
                }

                StyledTextField
                {
                    id: javaArgsTF
                    Layout.fillWidth: true
                    placeholderText: "Args"

                    validator: RegularExpressionValidator
                    {
                        regularExpression: /^[^\\/:*?"<>|]+$/
                    }
                }

                RowLayout
                {
                    id: javaRamContainer
                    spacing: ThemeManager.contentSpacingPx
                    Layout.fillWidth: true

                    readonly property bool xmsEmpty: javaXmsTF.text.length === 0
                    readonly property bool xmxEmpty: javaXmxTF.text.length === 0
                    readonly property bool xmsGreater: +javaXmsTF.text > +javaXmxTF.text
                    readonly property bool xmxLess: +javaXmxTF.text < +javaXmsTF.text

                    ColumnLayout
                    {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        spacing: ThemeManager.contentSpacingPx

                        Text
                        {
                            text: javaRamContainer.xmsEmpty ? "Min RAM (MB) Empty"
                                                            : javaRamContainer.xmsGreater ? "Higher than Max RAM"
                                                            : "Min RAM (MB)"
                            font.family: ThemeManager.font
                            font.weight: Font.DemiBold
                            color: javaRamContainer.xmsEmpty || javaRamContainer.xmsGreater ? ThemeManager.bad : ThemeManager.contrast
                        }

                        StyledTextField
                        {
                            id: javaXmsTF
                            Layout.fillWidth: true
                            text: AppConfigManager.defaultJavaXms
                            placeholderText: "Min"

                            validator: IntValidator
                            {
                                bottom: 1
                                top: 2147483647
                            }
                        }
                    }

                    ColumnLayout
                    {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        spacing: ThemeManager.contentSpacingPx
                        Text
                        {
                            text: javaRamContainer.xmxEmpty ? "Max RAM (MB) Empty"
                                                            : javaRamContainer.xmsGreater ? "Lower than Min RAM"
                                                            : "Max RAM (MB)"
                            font.family: ThemeManager.font
                            font.weight: Font.DemiBold
                            color: javaRamContainer.xmxEmpty || javaRamContainer.xmxLess ? ThemeManager.bad : ThemeManager.contrast
                        }

                        StyledTextField
                        {
                            id: javaXmxTF
                            Layout.fillWidth: true
                            text: AppConfigManager.defaultJavaXmx
                            placeholderText: "Max"

                            validator: IntValidator
                            {
                                bottom: 1
                                top: 2147483647
                            }
                        }
                    }
                }
            }
        }

        //-------------------------------------------------------------------
        // Create Cancel Import
        //-------------------------------------------------------------------
        RowLayout
        {
            StyledButton
            {
                text: "Cancel"
                Layout.preferredHeight: ThemeManager.fieldHeightPx
                Layout.preferredWidth: 120
                radius: ThemeManager.innerRadiusPx

                backgroundColor: ThemeManager.primary0
                backgroundColorHovered: ThemeManager.primary1
                contentColor: ThemeManager.contrast

                onClicked:
                {
                    root.reset()
                    root.close()
                }
            }

            HorizontalSpacer {}

            StyledCheckBox
            {
                onClicked: advancedSection.open = checked
            }

            Text
            {
                text: "Advanced"
                font.family: ThemeManager.font
                font.weight: Font.DemiBold
                color: ThemeManager.contrast
            }

            StyledButton
            {
                text: "Create"
                enabled: _valid
                Layout.preferredWidth: 120

                onClicked:
                {
                    root.createServer()
                    root.close()
                }
            }
        }
    }

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function reset()
    {
        setFlavor(FlavorInfo.VANILLA)
        serverNameTF.text = ""
        javaXmsTF.text = AppConfigManager.defaultJavaXms
        javaXmxTF.text = AppConfigManager.defaultJavaXmx
        javaArgsTF.text = ""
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
                                   "java")
    }

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------


    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------

    //Validations
    readonly property bool _valid: _nameValid && _advancedValid

    readonly property bool _advancedValid: !(javaRamContainer.xmsEmpty
                                             || javaRamContainer.xmsEmpty
                                             || javaRamContainer.xmsGreater
                                             || javaRamContainer.xmxLess)

    readonly property bool _resettable: serverNameTF.text.length > 0
                                       || _iconUrl !== ""
                                       || +javaXmsTF.text !== AppConfigManager.defaultJavaXms
                                       || +javaXmxTF.text !== AppConfigManager.defaultJavaXmx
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
}
