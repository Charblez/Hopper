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
    readonly property bool _valid: identityForm.nameValid && versionPicker.currentIndex >= 0 && javaSection.valid

    //Layout properties
    property bool _advancedSectionOpen: false

    //creation properties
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
        _advancedSectionOpen = false
        identityForm.name = ""
        identityForm.iconUrl = ""
        javaSection.reset()
    }

    function setFlavor(flavor)
    {
        VersionManifestManager.selectVersionList(flavor)
        _flavor = flavor
        //Kept when there is none, so the label stays while the section collapses
        if(_secondaryName.length > 0) buildSection.label = _secondaryName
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
    padding: 16
    //Pick up defaults changed in Settings since the last open
    onAboutToShow: reset()
    Component.onCompleted: reset()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledColumnLayout
    {
        anchors.fill: parent

        SectionHeader
        {
            text: "Create Server"
            font: ThemeManager.headingFont
            leftBarOn: false
            rightBarOn: false
        }

        NewServerIdentityForm
        {
            id: identityForm
            resettable: name.length > 0 || iconUrl !== "" || javaSection.modified
            onResetRequested: root.reset()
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

        VersionPicker
        {
            id: versionPicker
            Layout.fillWidth: true
            onCurrentValueChanged: root.selectSecondaries()
        }

        FlavorBuildSection
        {
            id: buildSection
            objectName: "newServerFlavorOptions"
            Layout.fillWidth: true
            open: root._secondaryName.length > 0
            labelWidth: versionPicker.labelWidth
        }

        NewServerJavaSection
        {
            id: javaSection
            Layout.fillWidth: true
            open: root._advancedSectionOpen
            defaults: SettingsManager.defaultsSettings
            minecraftVersion: root._version
        }

        StyledRowLayout /* Cancel, Advanced Toggle & Create */
        {
            StyledButton
            {
                text: "Cancel"
                secondary: true

                onClicked: root.close()
            }

            HorizontalSpacer {}

            StyledCheckBox
            {
                onClicked: root._advancedSectionOpen = checked
                checked: root._advancedSectionOpen
            }

            StyledText
            {
                text: "Advanced"
            }

            StyledButton
            {
                text: "Create"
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
