//---------------------------------------------------------------------------
// Filename: NewServerPopup.qml
// Author: Charles Bassani
// Description: Handles the creation of new servers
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
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _valid: identityForm.nameValid && versionPicker.currentIndex >= 0 && memoryEditor.valid

    readonly property DefaultsSettings _defaults: SettingsManager.defaultsSettings
    property int _flavor: FlavorInfo.VANILLA
    readonly property string _version: versionPicker.currentValue ? versionPicker.currentValue.version : ""
    readonly property string _secondaryName: VersionManifestManager.flavors[_flavorIndex()]
                                              ? VersionManifestManager.flavors[_flavorIndex()].secondaryName : ""

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function reset()
    {
        setFlavor(FlavorInfo.VANILLA)
        identityForm.reset()
        memoryEditor.setRange(_defaults.javaXms, _defaults.javaXmx)
        javaSection.open = false
        javaSection.javaPath = _defaults.javaBinary
        javaSection.javaArgs = _defaults.javaArgs
    }

    function setFlavor(flavor)
    {
        VersionManifestManager.selectVersionList(flavor)
        _flavor = flavor
        versionPicker.selectNewest()
        selectSecondaries()
    }

    function selectSecondaries()
    {
        //Read directly: _version may not have updated yet when the picker reports a change
        const version = versionPicker.currentValue ? versionPicker.currentValue.version : ""
        VersionManifestManager.selectSecondaries(_flavor, version)
        buildSection.selectLatest()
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

        const secondary = buildSection.choice
        const usesBuild = _flavor === FlavorInfo.PAPER || _flavor === FlavorInfo.PURPUR

        ServerManager.createServer(identityForm.name,
                                   versionPicker.currentValue,
                                   _flavor,
                                   usesBuild && secondary.length > 0 ? Number(secondary) : -1,
                                   usesBuild ? "" : secondary,
                                   "",
                                   identityForm.iconUrl,
                                   memoryEditor.minimumText,
                                   memoryEditor.maximumText,
                                   javaSection.javaArgs,
                                   javaSection.javaPath)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    width: 600
    height: Math.min(implicitHeight, parent ? parent.height - 24 : implicitHeight)
    padding: 16
    //Pick up defaults changed in Settings since the last open
    onAboutToShow: reset()
    Component.onCompleted: reset()

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias _advancedSectionOpen: javaSection.open

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledColumnLayout
    {
        anchors.fill: parent
        spacing: ThemeManager.contentSpacingPx * 1.5

        StyledRowLayout /* Title & Start Over */
        {
            Layout.fillWidth: true

            StyledText
            {
                Layout.fillWidth: true
                text: qsTr("New server")
                font: ThemeManager.headingFont
            }

            IconButton
            {
                iconSource: "../../rsc/icons/undo.svg"
                toolTipText: qsTr("Start over")
                onClicked: root.reset()
            }
        }

        ScrollView /* Only scrolls when the window is too short */
        {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            implicitHeight: form.implicitHeight
            contentWidth: availableWidth
            contentHeight: form.implicitHeight
            clip: true

            StyledColumnLayout
            {
                id: form
                width: scroll.availableWidth
                spacing: ThemeManager.contentSpacingPx * 1.5

                NewServerIdentityForm
                {
                    id: identityForm
                    Layout.fillWidth: true
                }

                FlavorPicker
                {
                    Layout.fillWidth: true
                    flavor: root._flavor
                    onChosen: (flavor) => root.setFlavor(flavor)
                }

                StyledRowLayout /* Version & Build */
                {
                    Layout.fillWidth: true

                    StyledColumnLayout
                    {
                        Layout.fillWidth: true
                        spacing: 4

                        StyledText
                        {
                            text: qsTr("Version")
                            font: ThemeManager.captionFont
                            color: ThemeManager.contrastDull
                        }

                        VersionPicker
                        {
                            id: versionPicker
                            Layout.fillWidth: true
                            onCurrentValueChanged: root.selectSecondaries()
                        }
                    }

                    FlavorBuildSection
                    {
                        id: buildSection
                        objectName: "newServerFlavorOptions"
                        Layout.preferredWidth: 180
                        Layout.maximumWidth: 180
                        visible: root._secondaryName.length > 0
                        label: root._secondaryName
                    }
                }

                StyledText /* Build Problem */
                {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font: ThemeManager.captionFont
                    color: ThemeManager.warning
                    text: buildSection.visible && VersionManifestManager.secondariesError.length > 0
                          ? qsTr("Couldn't load choices; the latest will be installed.") : ""
                }

                MemoryRangeEditor
                {
                    id: memoryEditor
                    namePrefix: "newServer"
                    Layout.fillWidth: true
                }

                NewServerJavaSection
                {
                    id: javaSection
                    Layout.fillWidth: true
                    minecraftVersion: root._version
                }
            }
        }

        StyledRowLayout /* Cancel & Create */
        {
            Layout.fillWidth: true

            StyledButton
            {
                text: qsTr("Cancel")
                secondary: true
                onClicked: root.close()
            }

            HorizontalSpacer {}

            StyledButton
            {
                objectName: "newServerCreateButton"
                text: qsTr("Create")
                enabled: root._valid

                onClicked:
                {
                    root.createServer()
                    root.close()
                }
            }
        }
    }
}
