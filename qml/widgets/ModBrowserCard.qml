//---------------------------------------------------------------------------
// Filename: ModBrowserCard.qml
// Author: Charles Bassani
// Description: Search result with stats and a download button
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Rectangle
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string title: ""
    property string description: ""
    property string author: ""
    property string iconUrl: ""
    property string categories: ""
    property real downloads: 0
    property bool installed: false

    //False when the author only allows downloads from their project page
    property bool downloadable: true
    property string downloadToolTip: qsTr("Download")
    property string blockedToolTip: qsTr("The author requires downloading from CurseForge")

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal detailsRequested()
    signal downloadRequested()
    signal openPageRequested()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function formatDownloads(count)
    {
        if(count >= 1000000) return (count / 1000000).toFixed(1) + "M"
        if(count >= 1000) return (count / 1000).toFixed(1) + "K"
        return Math.floor(Math.max(0, count)).toString()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: 96
    radius: ThemeManager.innerRadiusPx
    color: ThemeManager.surface2
    border.width: ThemeManager.borderWidthPx
    border.color: cardHover.hovered ? ThemeManager.primary0 : ThemeManager.surface3

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on border.color { StyledColorAnimation {} }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    HoverHandler { id: cardHover }

    MouseArea /* Opens Details; the download button sits above it */
    {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: root.detailsRequested()
    }

    StyledRowLayout
    {
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx
        spacing: ThemeManager.contentSpacingPx * 1.5

        ServerIcon /* Project Icon */
        {
            Layout.preferredWidth: 64
            Layout.preferredHeight: 64
            Layout.alignment: Qt.AlignVCenter
            source: root.iconUrl
            serverName: root.title
            font.pixelSize: 20
        }

        StyledColumnLayout /* Title, Description & Stats */
        {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: 4

            StyledRowLayout
            {
                Layout.fillWidth: true
                spacing: 8

                StyledText /* Title */
                {
                    Layout.fillWidth: true
                    Layout.maximumWidth: implicitWidth
                    text: root.title
                    font.pixelSize: 14
                }

                StyledText /* Author */
                {
                    Layout.fillWidth: true
                    text: root.author.length > 0 ? qsTr("by %1").arg(root.author) : ""
                    color: ThemeManager.contrastDull
                    font.pixelSize: 12
                }
            }

            StyledText /* Description */
            {
                Layout.fillWidth: true
                text: root.description
                color: ThemeManager.contrastDull
                font.pixelSize: 12
                font.weight: Font.Normal
                wrapMode: Text.WordWrap
                maximumLineCount: 2
            }

            StyledRowLayout /* Downloads & Categories */
            {
                Layout.fillWidth: true
                spacing: 4

                SvgIcon
                {
                    Layout.alignment: Qt.AlignVCenter
                    size: 12
                    source: "../../rsc/icons/download.svg"
                    color: ThemeManager.contrastDull
                }

                StyledText
                {
                    Layout.alignment: Qt.AlignVCenter
                    Layout.rightMargin: 8
                    text: root.formatDownloads(root.downloads)
                    color: ThemeManager.contrastDull
                    font.pixelSize: 11
                }

                SvgIcon
                {
                    Layout.alignment: Qt.AlignVCenter
                    visible: root.categories.length > 0
                    size: 12
                    source: "../../rsc/icons/tag.svg"
                    color: ThemeManager.contrastDull
                }

                StyledText
                {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    text: root.categories
                    color: ThemeManager.contrastDull
                    font.pixelSize: 11
                }
            }
        }

        IconButton /* Download */
        {
            Layout.alignment: Qt.AlignVCenter
            visible: !root.installed
            iconSize: 18
            implicitWidth: 36
            implicitHeight: 36
            iconSource: root.downloadable ? "../../rsc/icons/download.svg" : "../../rsc/icons/externalLink.svg"
            iconColor: cardHover.hovered ? ThemeManager.contrast : ThemeManager.contrastDull
            toolTipText: root.downloadable ? root.downloadToolTip : root.blockedToolTip
            onClicked: root.downloadable ? root.downloadRequested() : root.openPageRequested()
        }

        Item /* Installed Marker */
        {
            Layout.alignment: Qt.AlignVCenter
            visible: root.installed
            implicitWidth: 36
            implicitHeight: 36

            SvgIcon
            {
                anchors.centerIn: parent
                size: 18
                source: "../../rsc/icons/check.svg"
                color: ThemeManager.good
            }

            HoverHandler { id: installedHover }

            StyledToolTip
            {
                visible: installedHover.hovered
                text: qsTr("Installed")
            }
        }
    }
}
