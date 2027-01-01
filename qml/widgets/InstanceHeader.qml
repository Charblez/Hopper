//---------------------------------------------------------------------------
// Filename: InstanceHeader.qml
// Author: Charles Bassani
// Description: Dashboard header with a server's or client's identity,
//              controls and the tab switcher
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ContainerRect
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property GameInstance instance
    property var tabs: []            //Objects with a name and an icon
    property int currentIndex: 0

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    //Info section: 104px icon + 16px top/bottom/left margins = exact equal spacing on all 3 sides
    //Tab bar section sits below it inside the same card, so the gradient runs behind the switcher
    readonly property int _infoHeight: 136
    readonly property int _tabBarHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias details: detailsSlot.data    //Under the version
    property alias actions: actionsRow.data     //Beside Start and Stop

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal tabSelected(int index)

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: _infoHeight + _tabBarHeight

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    InstanceControls
    {
        id: controls
        instance: root.instance
    }

    ServerIconGradient
    {
        anchors.fill: parent
        instance: root.instance
        radius: root.radius
    }

    Rectangle /* Border above the gradient */
    {
        anchors.fill: parent
        radius: root.radius
        color: "transparent"
        border.color: root.border.color
        border.width: root.border.width
    }

    StyledRowLayout
    {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 16
        height: root._infoHeight - 32
        spacing: 18

        ServerIcon
        {
            Layout.preferredWidth: 104
            Layout.preferredHeight: 104
            Layout.alignment: Qt.AlignVCenter
            radius: ThemeManager.outerRadiusPx
            source: root.instance.iconPath
            serverName: root.instance.name
            borderWidth: 2
        }

        StyledColumnLayout /* Equally spaced title, flavor/version, and details */
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 2
            Layout.bottomMargin: 2
            spacing: 0

            StyledRowLayout /* Name & Favorite */
            {
                Layout.fillWidth: true
                spacing: 8

                StyledText
                {
                    Layout.maximumWidth: Math.max(120, root.width - 270 - actionsRow.implicitWidth)
                    text: root.instance.name
                    font: ThemeManager.titleFont
                }

                StyledCheckBox /* Favorite Toggle */
                {
                    implicitWidth: 28
                    implicitHeight: 28
                    iconSource: "../../rsc/icons/star.svg"
                    iconSize: 18
                    backgroundColor: "transparent"
                    backgroundColorHovered: ThemeManager.surface2
                    backgroundColorChecked: "transparent"
                    borderWidth: 0
                    iconColor: checked ? ThemeManager.warning : ThemeManager.contrastDull
                    iconColorHovered: checked ? ThemeManager.warning : ThemeManager.contrast
                    checked: root.instance.favorited
                    onClicked: controls.setFavorited(checked)

                    StyledToolTip
                    {
                        visible: parent.hovered
                        text: root.instance.favorited ? qsTr("Remove from favorites") : qsTr("Add to favorites")
                    }
                }

                HorizontalSpacer {}
            }

            VerticalSpacer {}

            StyledText /* Flavor & Version */
            {
                readonly property FlavorInfo flavorInfo: root.instance.flavorInfo
                readonly property string detail: flavorInfo.build > 0 ? qsTr("build %1").arg(flavorInfo.build)
                                                 : flavorInfo.loader.length > 0 ? flavorInfo.loader : ""
                text: [flavorInfo.flavorString, root.instance.versionInfo.version, detail]
                      .filter(part => part.length > 0).join("  •  ")
                color: ThemeManager.contrastDull
            }

            VerticalSpacer {}

            StyledColumnLayout { id: detailsSlot; Layout.fillWidth: true }
        }

        StyledColumnLayout /* Actions & Status */
        {
            Layout.alignment: Qt.AlignVCenter
            spacing: ThemeManager.contentSpacingPx

            StyledRowLayout
            {
                id: actionsRow
                Layout.alignment: Qt.AlignHCenter

                StartStopButton
                {
                    objectName: "startStopButton"
                    implicitWidth: ThemeManager.fieldHeightPx * 1.75
                    implicitHeight: implicitWidth
                    stoppable: controls.stoppable
                    startable: controls.startable
                    onStart: controls.start()
                    onStop: controls.stop()
                }
            }

            InstanceStatusPill
            {
                Layout.alignment: Qt.AlignHCenter
                instance: root.instance
            }
        }
    }

    Item /* Tab switcher, merged into the header card */
    {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root._tabBarHeight

        PageTabBar
        {
            anchors.centerIn: parent
            namePrefix: "dashboardTab"
            tabs: root.tabs
            currentIndex: root.currentIndex
            onTabSelected: (index) => root.tabSelected(index)
        }
    }
}
