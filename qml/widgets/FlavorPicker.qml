//---------------------------------------------------------------------------
// Filename: FlavorPicker.qml
// Author: Charles Bassani
// Description: Chooses what a new server runs across three rows: Vanilla,
//              mod flavors, and plugin flavors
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

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property var _rows: [
        { label: qsTr("Vanilla"), icon: "../../rsc/icons/box.svg", type: FlavorInfo.NONE,
          hint: qsTr("Minecraft as it comes") },
        { label: qsTr("Mods"), icon: "../../rsc/icons/puzzle.svg", type: FlavorInfo.MODS,
          hint: qsTr("Changes the game; players usually need the same mods") },
        { label: qsTr("Plugins"), icon: "../../rsc/icons/plug.svg", type: FlavorInfo.PLUGINS,
          hint: qsTr("Server-side add-ons; players join with the normal game") }
    ]

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal chosen(int flavor)

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    spacing: 4

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledText
    {
        text: qsTr("Flavor")
        font: ThemeManager.captionFont
        color: ThemeManager.contrastDull
    }

    ButtonGroup { id: flavorGroup }

    Repeater
    {
        model: root._rows

        StyledRowLayout
        {
            id: rowItem
            required property var modelData
            Layout.fillWidth: true

            StyledText
            {
                Layout.preferredWidth: 56
                Layout.alignment: Qt.AlignVCenter
                text: rowItem.modelData.label
                font: ThemeManager.captionFont
                color: ThemeManager.contrastDull
            }

            Repeater
            {
                model: VersionManifestManager.flavors.filter(entry => entry.loaderType === rowItem.modelData.type)

                StyledRadioButton
                {
                    id: flavorButton
                    required property var modelData
                    objectName: "flavorButton" + modelData.flavorString
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: ThemeManager.fieldHeightPx
                    iconSource: rowItem.modelData.type === FlavorInfo.NONE ? rowItem.modelData.icon : ""
                    iconSize: 16
                    text: modelData.flavorString
                    checked: root.flavor === modelData.flavor
                    ButtonGroup.group: flavorGroup
                    onClicked: root.chosen(modelData.flavor)

                    StyledToolTip
                    {
                        visible: flavorButton.hovered
                        text: rowItem.modelData.hint
                    }
                }
            }
        }
    }
}
