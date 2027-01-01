//---------------------------------------------------------------------------
// Filename: ModSideChip.qml
// Author: Charles Bassani
// Description: Toggle for results made for this side only; Modrinth alone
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
    readonly property bool _client: root.browser !== null && root.browser.instance !== null
                                   && root.browser.instance.isClient
    readonly property bool _filterActive: _modrinthSource && root.browser.sideOnly

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal toggled()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitWidth: sideChip.implicitWidth
    implicitHeight: ThemeManager.fieldHeightPx

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    HoverHandler { id: sideHover }

    Button
    {
        id: sideChip
        objectName: "modsSideChip"
        anchors.fill: parent
        visible: root.visible
        enabled: root.networkOnline && root._modrinthSource
        property bool active: root._filterActive
        opacity: enabled ? 1.0 : 0.4
        implicitWidth: sideContent.implicitWidth + 18
        implicitHeight: ThemeManager.fieldHeightPx
        padding: 0
        hoverEnabled: true
        focusPolicy: Qt.NoFocus
        onClicked: root.toggled()

        Behavior on opacity { StyledNumberAnimation {} }

        background: Rectangle
        {
            radius: ThemeManager.innerRadiusPx
            color: sideChip.active ? ThemeManager.primaryFill
                 : sideChip.enabled && (sideChip.hovered || sideChip.down) ? ThemeManager.surface2
                 : "transparent"
            border.width: ThemeManager.borderWidthPx
            border.color: sideChip.active ? ThemeManager.primary0 : ThemeManager.surface3

            Behavior on color { StyledColorAnimation {} }
            Behavior on border.color { StyledColorAnimation {} }
        }

        contentItem: Item
        {
            implicitWidth: sideContent.implicitWidth
            implicitHeight: sideContent.implicitHeight

            StyledRowLayout
            {
                id: sideContent
                anchors.centerIn: parent
                spacing: 6

                SvgIcon
                {
                    Layout.alignment: Qt.AlignVCenter
                    size: 14
                    source: "../../rsc/icons/globe.svg"
                    color: sideChip.active ? ThemeManager.primary1
                         : sideChip.enabled && sideChip.hovered ? ThemeManager.contrast
                         : ThemeManager.contrastDull
                }

                StyledText
                {
                    Layout.alignment: Qt.AlignVCenter
                    text: root._client ? qsTr("Client-side") : qsTr("Server-side")
                    font: ThemeManager.captionFont
                    color: sideChip.active ? ThemeManager.primary1
                         : sideChip.enabled && sideChip.hovered ? ThemeManager.contrast
                         : ThemeManager.contrastDull
                }
            }
        }
    }

    StyledToolTip
    {
        objectName: "modsSideToolTip"
        visible: sideHover.hovered
        text: !root._modrinthSource ? (root._client ? qsTr("Client-side filtering is only available on Modrinth")
                                                    : qsTr("Server-side filtering is only available on Modrinth"))
            : root.browser.sideOnly ? qsTr("Showing server-compatible %1 only").arg(root.contentPluralLower)
            : qsTr("Showing all %1 (including client-only)").arg(root.contentPluralLower)
    }
}
