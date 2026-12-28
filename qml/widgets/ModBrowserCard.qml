//---------------------------------------------------------------------------
// Filename: ModBrowserCard.qml
// Author: Charles Bassani
// Description: Search result with stats and a download button
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

import "mods/ModProject.js" as ModProject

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

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal detailsRequested()
    signal downloadRequested()
    signal openPageRequested()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: 96
    radius: ThemeManager.innerRadiusPx
    color: ThemeManager.surface1
    border.width: ThemeManager.borderWidthPx
    border.color: cardHover.hovered ? ThemeManager.primary0 : ThemeManager.surface2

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
                    Layout.maximumWidth: Math.ceil(implicitWidth)    //Fractions would elide or wrap it
                    text: root.title
                    textFormat: Text.PlainText
                    font: ThemeManager.subheadingFont
                }

                StyledText /* Author */
                {
                    Layout.fillWidth: true
                    text: root.author.length > 0 ? qsTr("by %1").arg(root.author) : ""
                    textFormat: Text.PlainText
                    color: ThemeManager.contrastDull
                    font: ThemeManager.captionFont
                }
            }

            StyledText /* Description */
            {
                Layout.fillWidth: true
                text: root.description
                textFormat: Text.PlainText
                color: ThemeManager.contrastDull
                font: ThemeManager.captionFont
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
                    text: ModProject.formatDownloads(root.downloads)
                    color: ThemeManager.contrastDull
                    font: ThemeManager.captionFont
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
                    textFormat: Text.PlainText
                    color: ThemeManager.contrastDull
                    font: ThemeManager.captionFont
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
            toolTipText: root.downloadable ? root.downloadToolTip : qsTr("The author requires downloading from CurseForge")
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
