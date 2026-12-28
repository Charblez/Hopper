//---------------------------------------------------------------------------
// Filename: PlayerFilterRow.qml
// Author: Charles Bassani
// Description: Picks which players the list shows
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int filter: PlayerFilterProxyModel.ALL

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property var _filters: [
        { name: qsTr("All"), key: "All", value: PlayerFilterProxyModel.ALL },
        { name: qsTr("Online"), key: "Online", value: PlayerFilterProxyModel.ONLINE },
        { name: qsTr("Ops"), key: "Ops", value: PlayerFilterProxyModel.OPS },
        { name: qsTr("Whitelisted"), key: "Whitelisted", value: PlayerFilterProxyModel.WHITELISTED },
        { name: qsTr("Banned"), key: "Banned", value: PlayerFilterProxyModel.BANNED }
    ]

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal chosen(int filter)

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ButtonGroup { id: filterGroup }

    Repeater
    {
        model: root._filters

        StyledRadioButton
        {
            required property var modelData
            objectName: "playerFilter" + modelData.key
            implicitWidth: implicitContentWidth + 24
            implicitHeight: 28
            radius: 14
            backgroundColor: ThemeManager.surface1
            borderColor: ThemeManager.surface2
            text: modelData.name
            checked: root.filter === modelData.value
            ButtonGroup.group: filterGroup
            onClicked: root.chosen(modelData.value)
        }
    }

    HorizontalSpacer {}
}
