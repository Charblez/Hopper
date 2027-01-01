//---------------------------------------------------------------------------
// Filename: ModpackPopup.qml
// Author: Charles Bassani
// Description: Confirms installing a modpack into a server or client, and afterwards
//              lists files the author only lets CurseForge distribute
//---------------------------------------------------------------------------
pragma ComponentBehavior: Bound

import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

import "../widgets/mods/ModProject.js" as ModProject

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledPopup
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property ModManager manager: null
    property GameInstance instance: null

    readonly property bool _busy: instance !== null && instance.busy
    readonly property bool _client: instance !== null && instance.isClient

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool _confirming: true
    property var _pack: ({})
    property var _blocked: []

    readonly property string _title: String(_pack.title || qsTr("Modpack"))

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function confirm(pack)
    {
        root._confirming = true
        root._pack = pack || ({})
        root._blocked = []
        root.open()
    }

    function showBlocked(title, blocked)
    {
        root._confirming = false
        root._pack = ({ title: title })
        root._blocked = blocked || []
        root.open()
    }

    function _install()
    {
        if(!root.manager || root._busy) return
        root.manager.installModpack(String(root._pack.projectId || ""),
                                    String(root._pack.title || ""),
                                    String(root._pack.source || ""))
        root.close()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "modpackPopup"
    width: Math.min(460, parent ? parent.width - 80 : 460)
    padding: ThemeManager.contentSpacingPx * 2

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: StyledColumnLayout
    {
        StyledRowLayout /* Title & Close */
        {
            Layout.fillWidth: true

            SvgIcon
            {
                Layout.alignment: Qt.AlignVCenter
                size: 20
                source: "../../rsc/icons/layers.svg"
                color: ThemeManager.contrastDull
            }

            StyledText
            {
                Layout.fillWidth: true
                text: root._confirming ? qsTr("Install %1?").arg(root._title)
                                       : qsTr("%1 installed").arg(root._title)
                textFormat: Text.PlainText
                font: ThemeManager.headingFont
            }

            StyledButton
            {
                implicitWidth: ThemeManager.fieldHeightPx
                secondary: true
                iconSize: 16
                iconSource: "../../rsc/icons/cross.svg"
                onClicked: root.close()
            }
        }

        StyledText /* What Happens */
        {
            Layout.fillWidth: true
            text: root._confirming
                  ? (root._client ? qsTr("Adds mods and overwrites config files in this client's folder. The game must be closed.")
                                     : qsTr("Adds mods and overwrites config files in this server's folder. The server must be stopped."))
                  : qsTr("Download these from CurseForge into the mods folder:")
            color: ThemeManager.contrastDull
            font: ThemeManager.bodyFont
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
        }

        FeedbackBanner /* Running Server */
        {
            objectName: "modpackBusyBanner"
            kind: "warning"
            text: root._confirming && root._busy ? (root._client ? qsTr("Close the game first") : qsTr("Stop the server first")) : ""
        }

        ListView /* Files To Download By Hand */
        {
            id: blockedList
            objectName: "modpackBlockedList"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 280)
            visible: !root._confirming && root._blocked.length > 0
            clip: true
            spacing: 4
            boundsBehavior: Flickable.StopAtBounds
            model: root._confirming ? [] : root._blocked

            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Rectangle
            {
                id: blockedRow
                required property var modelData

                width: blockedList.width
                implicitHeight: 40
                radius: ThemeManager.innerRadiusPx
                color: ThemeManager.surface2
                border.width: ThemeManager.borderWidthPx
                border.color: ThemeManager.surface3

                StyledRowLayout
                {
                    anchors.fill: parent
                    anchors.leftMargin: ThemeManager.contentSpacingPx
                    anchors.rightMargin: 4

                    StyledText
                    {
                        Layout.fillWidth: true
                        text: String(blockedRow.modelData.name || "")
                        textFormat: Text.PlainText
                    }

                    IconButton
                    {
                        enabled: String(blockedRow.modelData.url || "").length > 0
                        iconSource: "../../rsc/icons/externalLink.svg"
                        toolTipText: qsTr("Open on CurseForge")
                        onClicked: ModProject.openUrl(blockedRow.modelData.url)
                    }
                }
            }
        }

        StyledRowLayout /* Actions */
        {
            Layout.fillWidth: true
            Layout.topMargin: 4

            HorizontalSpacer {}

            StyledButton
            {
                implicitWidth: 110
                secondary: true
                text: root._confirming ? qsTr("Cancel") : qsTr("Done")
                onClicked: root.close()
            }

            StyledButton
            {
                objectName: "modpackInstallButton"
                implicitWidth: 110
                visible: root._confirming
                enabled: !root._busy && root.manager !== null && !root.manager.installActive
                text: qsTr("Install")
                onClicked: root._install()
            }
        }
    }
}
