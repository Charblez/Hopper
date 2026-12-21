//---------------------------------------------------------------------------
// Filename: ServerOverviewCard.qml
// Author: Charles Bassani
// Description: At-a-glance gameplay settings of a server
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
DashboardCard
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server
    required property ServerPropertiesModel propertiesModel
    property bool wide: false     //Side by side with another card

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function titleCase(value)
    {
        if(!value || value.length === 0) return "—"
        return value.charAt(0).toUpperCase() + value.slice(1)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    title: qsTr("Overview")
    titlePixelSize: 16
    iconSource: "../../rsc/icons/home.svg"

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    GridLayout
    {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: ThemeManager.contentSpacingPx * 2
        rowSpacing: ThemeManager.contentSpacingPx * 2

        StatItem
        {
            iconSource: "../../rsc/icons/gamepad.svg"
            label: qsTr("Gamemode")
            value: root.propertiesModel.count > 0
                   ? root.titleCase(root.propertiesModel.value("gamemode"))
                   : "—"
        }

        StatItem
        {
            iconSource: "../../rsc/icons/sliders.svg"
            label: qsTr("Difficulty")
            value: root.propertiesModel.count > 0
                   ? root.titleCase(root.propertiesModel.value("difficulty"))
                   : "—"
        }

        StatItem
        {
            iconSource: "../../rsc/icons/users.svg"
            label: qsTr("Max players")
            value: root.propertiesModel.count > 0
                   ? (root.propertiesModel.value("max-players") || "20")
                   : "—"
        }

        StatItem
        {
            readonly property bool whitelistOn: root.propertiesModel.count > 0
                                                && root.propertiesModel.value("white-list") === "true"
            iconSource: "../../rsc/icons/shield.svg"
            iconColor: whitelistOn ? ThemeManager.good : ThemeManager.contrastDull
            label: qsTr("Whitelist")
            value: root.propertiesModel.count > 0
                   ? (whitelistOn ? qsTr("On") : qsTr("Off"))
                   : "—"
            valueColor: whitelistOn ? ThemeManager.good : ThemeManager.contrastDull
        }

        StatItem
        {
            iconSource: "../../rsc/icons/globe.svg"
            label: qsTr("World")
            value: root.propertiesModel.count > 0
                   ? (root.propertiesModel.value("level-name") || "world")
                   : "—"
            monospace: true
        }

        StatItem
        {
            iconSource: "../../rsc/icons/calendar.svg"
            label: qsTr("Created")
            value: root.server.createdAt && !isNaN(root.server.createdAt.getTime())
                   ? Qt.formatDate(root.server.createdAt, "MMM d, yyyy")
                   : "—"
        }
    }

    VerticalSpacer { visible: root.wide }
}
