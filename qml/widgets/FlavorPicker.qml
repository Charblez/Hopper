//---------------------------------------------------------------------------
// Filename: FlavorPicker.qml
// Author: Charles Bassani
// Description: Chooses what a new server or client runs: Vanilla, or a
//              flavor for plugins (servers only) or mods
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int flavor: FlavorInfo.VANILLA
    property bool forClient: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property var _types: [
        { name: qsTr("Vanilla"), key: "Vanilla", type: FlavorInfo.NONE, icon: "../../rsc/icons/box.svg",
          hint: qsTr("Minecraft as it comes") },
        { name: qsTr("Plugins"), key: "Plugins", type: FlavorInfo.PLUGINS, icon: "../../rsc/icons/plug.svg",
          hint: qsTr("Server-side add-ons; players join with the normal game") },
        { name: qsTr("Mods"), key: "Mods", type: FlavorInfo.MODS, icon: "../../rsc/icons/puzzle.svg",
          hint: forClient ? qsTr("Changes the game") : qsTr("Changes the game; players usually need the same mods") }
    ].filter(type => !forClient || type.type !== FlavorInfo.PLUGINS)
    readonly property int _type: _typeOf(flavor)
    property int _listedType: FlavorInfo.PLUGINS    //Kept while the flavor row collapses

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal chosen(int flavor)

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _typeOf(flavor)
    {
        const info = VersionManifestManager.flavors.find(entry => entry.flavor === flavor)
        return info ? info.loaderType : FlavorInfo.NONE
    }

    function _chooseType(type)
    {
        if(type === _type) return
        const first = VersionManifestManager.flavors.find(entry => entry.loaderType === type)
        if(first) chosen(first.flavor)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    spacing: 0
    on_TypeChanged: if(_type !== FlavorInfo.NONE) _listedType = _type

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledText
    {
        Layout.bottomMargin: 4
        text: qsTr("Type")
        font: ThemeManager.captionFont
        color: ThemeManager.contrastDull
    }

    StyledRowLayout /* Types */
    {
        Layout.fillWidth: true

        ButtonGroup { id: typeGroup }

        Repeater
        {
            model: root._types

            StyledRadioButton
            {
                id: typeButton
                required property var modelData
                objectName: "serverType" + modelData.key
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: ThemeManager.fieldHeightPx
                iconSource: modelData.icon
                iconSize: 16
                text: modelData.name
                checked: root._type === modelData.type
                ButtonGroup.group: typeGroup
                onClicked: root._chooseType(modelData.type)

                StyledToolTip
                {
                    visible: typeButton.hovered
                    text: typeButton.modelData.hint
                }
            }
        }
    }

    ExpandableSection /* Flavors of the Type */
    {
        Layout.fillWidth: true
        open: root._type !== FlavorInfo.NONE

        contentItem: StyledRowLayout
        {
            anchors.left: parent.left
            anchors.right: parent.right
            height: implicitHeight
            implicitHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx

            ButtonGroup { id: flavorGroup }

            Repeater
            {
                model: VersionManifestManager.flavors

                StyledRadioButton
                {
                    required property var modelData
                    objectName: "flavorButton" + modelData.flavorString
                    visible: modelData.loaderType === root._listedType
                    Layout.topMargin: ThemeManager.contentSpacingPx
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: ThemeManager.fieldHeightPx
                    text: modelData.flavorString
                    checked: root.flavor === modelData.flavor
                    ButtonGroup.group: flavorGroup
                    onClicked: root.chosen(modelData.flavor)
                }
            }
        }
    }
}
