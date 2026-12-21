//---------------------------------------------------------------------------
// Filename: ModDetailsHeader.qml
// Author: Charles Bassani
// Description: Icon, name and stats of the project in the details view, with
//              its download and project page buttons
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts
import "ModProject.js" as ModProject

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property ModInstaller installer

    //Search result, installed mod or full project details
    property var project: ({})
    property string title: ""
    property bool installed: false
    property bool modpack: false
    property bool networkOnline: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property string _projectId: String(root.project.projectId || "").trim()
    readonly property bool _downloadable: root.project.downloadable !== false
    readonly property bool _downloaded: !root.modpack
                                        && (root.installed || root.installer.isInstalled(root._projectId))

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _metaText()
    {
        let parts = []
        if(root.project.version) parts.push(root.project.version)
        if(root.project.categories) parts.push(root.project.categories)
        if(root.project.downloads !== undefined && Number(root.project.downloads) > 0)
            parts.push(qsTr("%1 downloads").arg(ModProject.formatDownloads(Number(root.project.downloads))))
        return parts.join("  •  ")
    }

    function _download()
    {
        if(root._downloaded) return
        if(root.modpack) root.installer.installModpack(root.project)
        else root.installer.install(root.project)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    spacing: ThemeManager.contentSpacingPx * 1.5

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerIcon
    {
        Layout.preferredWidth: 56
        Layout.preferredHeight: 56
        Layout.alignment: Qt.AlignTop
        source: String(root.project.iconUrl || "")
        serverName: root.title
    }

    StyledColumnLayout /* Title, Author & Meta */
    {
        Layout.fillWidth: true
        Layout.alignment: Qt.AlignVCenter
        spacing: 3

        StyledRowLayout
        {
            Layout.fillWidth: true
            spacing: 8

            StyledText /* Title */
            {
                Layout.fillWidth: true
                Layout.maximumWidth: Math.ceil(implicitWidth)    //Fractions would elide or wrap it
                text: root.title
                textFormat: Text.PlainText
                font: ThemeManager.headingFont
            }

            Rectangle /* Installed Badge */
            {
                Layout.alignment: Qt.AlignVCenter
                visible: root._downloaded
                implicitWidth: installedLabel.implicitWidth + 14
                implicitHeight: 18
                radius: implicitHeight / 2
                color: ThemeManager.goodFill

                StyledText
                {
                    id: installedLabel
                    anchors.centerIn: parent
                    text: qsTr("Installed")
                    font: ThemeManager.captionFont
                    color: ThemeManager.good
                }
            }

            HorizontalSpacer {}
        }

        StyledText /* Author */
        {
            Layout.fillWidth: true
            text: root.project.author ? qsTr("by %1").arg(root.project.author) : ""
            textFormat: Text.PlainText
            color: ThemeManager.contrastDull
            font: ThemeManager.captionFont
        }

        StyledText /* Version, Categories & Downloads */
        {
            Layout.fillWidth: true
            text: root._metaText()
            textFormat: Text.PlainText
            color: ThemeManager.contrastDull
            font: ThemeManager.captionFont
            wrapMode: Text.WordWrap
            maximumLineCount: 2
        }

        StyledText /* Installed File */
        {
            Layout.fillWidth: true
            text: root.installed && root.project.fileName ? root.project.fileName : ""
            textFormat: Text.PlainText
            color: ThemeManager.contrastDull
            font: ThemeManager.captionFont
            elide: Text.ElideMiddle
        }
    }

    IconButton /* Download, or Install for modpacks */
    {
        objectName: "modsDetailsDownloadButton"
        Layout.alignment: Qt.AlignTop
        visible: !root._downloaded && root._downloadable
        enabled: root.networkOnline && root._projectId.length > 0
        iconSize: 18
        iconSource: "../../rsc/icons/download.svg"
        toolTipText: root.modpack ? qsTr("Install modpack") : qsTr("Download")
        onClicked: root._download()
    }

    IconButton /* Open Project Page; the only way when downloads are blocked */
    {
        objectName: "modsDetailsOpenPageButton"
        Layout.alignment: Qt.AlignTop
        enabled: root.installer.pageUrl(root.project).length > 0
        iconSize: root._downloadable ? 16 : 18
        iconSource: "../../rsc/icons/externalLink.svg"
        toolTipText: root._downloadable || root._downloaded
                     ? qsTr("Open on %1").arg(ModProject.sourceLabel(String(root.project.source || "modrinth")))
                     : qsTr("The author requires downloading from CurseForge")
        onClicked: root.installer.openPage(root.project)
    }
}
