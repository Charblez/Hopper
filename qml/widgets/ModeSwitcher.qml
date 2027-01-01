//---------------------------------------------------------------------------
// Filename: ModeSwitcher.qml
// Author: Charles Bassani
// Description: Switches the side bar and home page between servers and
//              clients; icons only, stacked, while the side bar is collapsed
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Rectangle
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property bool showClients: false
    property bool collapsed: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property int _inset: 3
    readonly property var _modes: [
        { name: qsTr("Servers"), key: "modeServers", clients: false, icon: "../../rsc/icons/server.svg" },
        { name: qsTr("Clients"), key: "modeClients", clients: true, icon: "../../rsc/icons/gamepad.svg" }
    ]

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal chosen(bool showClients)

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: segments.implicitHeight + _inset * 2
    radius: ThemeManager.innerRadiusPx / 2
    color: ThemeManager.surface0
    border.color: ThemeManager.surface2
    border.width: ThemeManager.borderWidthPx

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    GridLayout
    {
        id: segments
        anchors.fill: parent
        anchors.margins: root._inset
        columns: root.collapsed ? 1 : 2
        columnSpacing: root._inset
        rowSpacing: root._inset

        Repeater
        {
            model: root._modes

            StyledButton
            {
                id: segment
                required property var modelData
                readonly property bool selected: modelData.clients === root.showClients

                objectName: modelData.key
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: ThemeManager.fieldHeightPx - root._inset * 2
                padding: 0
                radius: root.radius - 1
                borderWidth: 0
                iconSize: 16
                iconSource: modelData.icon
                text: root.collapsed ? "" : modelData.name
                Accessible.name: modelData.name

                backgroundColor: selected ? ThemeManager.primaryFill : "transparent"
                backgroundColorHovered: selected ? ThemeManager.primaryFill : ThemeManager.surface2
                contentColor: selected ? ThemeManager.contrast : ThemeManager.contrastDull
                onClicked: if(!selected) root.chosen(modelData.clients)

                StyledToolTip
                {
                    //Beside the segment, as above would cover the other one
                    x: segment.width + ThemeManager.contentSpacingPx
                    y: (segment.height - height) / 2
                    visible: segment.hovered && root.collapsed
                    text: segment.modelData.name
                }
            }
        }
    }
}
