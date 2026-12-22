//---------------------------------------------------------------------------
// Filename: ModServerSideChip.qml
// Author: Charles Bassani
// Description: Toggle for server-compatible results only; Modrinth alone
//              supports the filter
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property ModBrowserModel browser
    property bool networkOnline: false
    property string contentPluralLower: qsTr("mods")

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _modrinthSource: root.browser.source !== "curseforge"
    readonly property bool _filterActive: _modrinthSource && root.browser.serverSideOnly

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal toggled()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitWidth: serverSideChip.implicitWidth
    implicitHeight: ThemeManager.fieldHeightPx

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    HoverHandler { id: serverSideHover }

    Button
    {
        id: serverSideChip
        objectName: "modsServerSideChip"
        anchors.fill: parent
        visible: root.visible
        enabled: root.networkOnline && root._modrinthSource
        property bool active: root._filterActive
        opacity: enabled ? 1.0 : 0.4
        implicitWidth: serverSideContent.implicitWidth + 18
        implicitHeight: ThemeManager.fieldHeightPx
        padding: 0
        hoverEnabled: true
        focusPolicy: Qt.NoFocus
        onClicked: root.toggled()

        Behavior on opacity { StyledNumberAnimation {} }

        background: Rectangle
        {
            radius: ThemeManager.innerRadiusPx
            color: serverSideChip.active ? ThemeManager.primaryFill
                 : serverSideChip.enabled && (serverSideChip.hovered || serverSideChip.down) ? ThemeManager.surface2
                 : "transparent"
            border.width: ThemeManager.borderWidthPx
            border.color: serverSideChip.active ? ThemeManager.primary0 : ThemeManager.surface3

            Behavior on color { StyledColorAnimation {} }
            Behavior on border.color { StyledColorAnimation {} }
        }

        contentItem: Item
        {
            implicitWidth: serverSideContent.implicitWidth
            implicitHeight: serverSideContent.implicitHeight

            StyledRowLayout
            {
                id: serverSideContent
                anchors.centerIn: parent
                spacing: 6

                SvgIcon
                {
                    Layout.alignment: Qt.AlignVCenter
                    size: 14
                    source: "../../rsc/icons/globe.svg"
                    color: serverSideChip.active ? ThemeManager.primary1
                         : serverSideChip.enabled && serverSideChip.hovered ? ThemeManager.contrast
                         : ThemeManager.contrastDull
                }

                StyledText
                {
                    Layout.alignment: Qt.AlignVCenter
                    text: qsTr("Server-side")
                    font: ThemeManager.captionFont
                    color: serverSideChip.active ? ThemeManager.primary1
                         : serverSideChip.enabled && serverSideChip.hovered ? ThemeManager.contrast
                         : ThemeManager.contrastDull
                }
            }
        }
    }

    StyledToolTip
    {
        objectName: "modsServerSideToolTip"
        visible: serverSideHover.hovered
        text: !root._modrinthSource ? qsTr("Server-side filtering is only available on Modrinth")
            : root.browser.serverSideOnly ? qsTr("Showing server-compatible %1 only").arg(root.contentPluralLower)
            : qsTr("Showing all %1 (including client-only)").arg(root.contentPluralLower)
    }
}
