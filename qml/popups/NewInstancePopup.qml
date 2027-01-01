//---------------------------------------------------------------------------
// Filename: NewInstancePopup.qml
// Author: Charles Bassani
// Description: Handles the creation of new servers and clients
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
    property bool forClient: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _valid: identityForm.nameValid && versionPicker.currentIndex >= 0 && javaSection.memoryValid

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
        javaSection.setMemoryRange(_defaults.javaXms, _defaults.javaXmx)
        javaSection.open = false
        javaSection.javaPath = forClient ? "" : _defaults.javaBinary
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

    function create()
    {
        if(!_valid) return
        forClient ? _createClient() : _createServer()
    }

    function _createClient()
    {
        ClientManager.createClient(identityForm.name,
                                   versionPicker.currentValue,
                                   _flavor,
                                   buildSection.choice,
                                   identityForm.iconUrl,
                                   javaSection.minimumRam,
                                   javaSection.maximumRam,
                                   javaSection.javaArgs,
                                   javaSection.javaPath)
    }

    function _createServer()
    {
        const secondary = buildSection.choice
        const usesBuild = _flavor === FlavorInfo.PAPER || _flavor === FlavorInfo.PURPUR

        ServerManager.createServer(identityForm.name,
                                   versionPicker.currentValue,
                                   _flavor,
                                   usesBuild && secondary.length > 0 ? Number(secondary) : -1,
                                   usesBuild ? "" : secondary,
                                   "",
                                   identityForm.iconUrl,
                                   javaSection.minimumRam,
                                   javaSection.maximumRam,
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
                text: root.forClient ? qsTr("New client") : qsTr("New server")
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

                NewInstanceIdentityForm
                {
                    id: identityForm
                    forClient: root.forClient
                    Layout.fillWidth: true
                }

                FlavorPicker
                {
                    Layout.fillWidth: true
                    flavor: root._flavor
                    forClient: root.forClient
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
                            //Clients can't install the older Forge versions yet
                            minimumVersion: root.forClient && root._flavor === FlavorInfo.FORGE ? "1.20.1" : ""
                            Layout.fillWidth: true
                            onCurrentValueChanged: root.selectSecondaries()
                        }
                    }

                    FlavorBuildSection
                    {
                        id: buildSection
                        objectName: "newInstanceFlavorOptions"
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

                NewInstanceJavaSection
                {
                    id: javaSection
                    Layout.fillWidth: true
                    minecraftVersion: root._version
                    automaticJava: root.forClient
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
                objectName: "newInstanceCreateButton"
                text: qsTr("Create")
                enabled: root._valid

                onClicked:
                {
                    root.create()
                    root.close()
                }
            }
        }
    }
}
