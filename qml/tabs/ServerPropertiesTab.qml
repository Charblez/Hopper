//---------------------------------------------------------------------------
// Filename: ServerPropertiesTab.qml
// Author: Charles Bassani
// Description: Edits a server's server.properties
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property ServerPropertiesModel propertiesModel

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _categoryIcon(category)
    {
        switch(category)
        {
            case "Gameplay": return "../../rsc/icons/gamepad.svg"
            case "Players": return "../../rsc/icons/users.svg"
            case "World": return "../../rsc/icons/image.svg"
            case "Performance": return "../../rsc/icons/cpu.svg"
            case "Network": return "../../rsc/icons/globe.svg"
            case "Security": return "../../rsc/icons/shield.svg"
            case "General":
            case "Server": return "../../rsc/icons/settings.svg"
            default: return "../../rsc/icons/sliders.svg"
        }
    }

    function _scrollToCategory(index)
    {
        const card = cardRepeater.itemAt(index)
        const flick = scrollView.contentItem
        if(!card || !flick) return
        const y = card.mapToItem(flick.contentItem, 0, 0).y
        scrollAnimation.to = Math.max(0, Math.min(y, flick.contentHeight - flick.height))
        scrollAnimation.restart()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverPropertiesTab"
    spacing: ThemeManager.contentSpacingPx * 1.5

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    NumberAnimation /* Jump-Chip Scrolling */
    {
        id: scrollAnimation
        target: scrollView.contentItem
        property: "contentY"
        duration: ThemeManager.transitionTime * 2
        easing.type: Easing.OutCubic
    }

    ServerPropertiesFilterProxyModel /* All Matches */
    {
        id: allMatches
        sourceModel: root.propertiesModel
        filterText: toolbar.text
        hiddenKeys: ["motd"]
    }

    StyledColumnLayout /* Search & Jump Chips */
    {
        Layout.fillWidth: true
        visible: root.propertiesModel.exists
        spacing: ThemeManager.contentSpacingPx

        PageToolbar
        {
            id: toolbar
            searchName: "propertiesSearch"
            resultText: text.length > 0 ? qsTr("%1 matches").arg(allMatches.count) : ""
        }

        Flow /* Jump Chips */
        {
            Layout.fillWidth: true
            spacing: ThemeManager.contentSpacingPx * 0.75

            Repeater
            {
                model: root.propertiesModel.categories

                StyledButton
                {
                    id: chip
                    required property string modelData
                    required property int index

                    objectName: "propertiesChip_" + modelData
                    visible: chipProxy.count > 0
                    secondary: true
                    implicitWidth: implicitContentWidth + 24
                    implicitHeight: 28
                    radius: 14
                    backgroundColor: ThemeManager.surface1
                    backgroundColorHovered: ThemeManager.surface2
                    borderColor: ThemeManager.surface2
                    iconSource: root._categoryIcon(modelData)
                    iconSize: 14
                    text: modelData
                    onClicked: root._scrollToCategory(index)

                    ServerPropertiesFilterProxyModel
                    {
                        id: chipProxy
                        sourceModel: root.propertiesModel
                        category: chip.modelData
                        filterText: toolbar.text
                        hiddenKeys: ["motd"]
                    }
                }
            }
        }
    }

    FeedbackBanner /* Unreadable File */
    {
        kind: "bad"
        text: root.propertiesModel.dirty ? "" : root.propertiesModel.errorText
    }

    FeedbackBanner /* Changed Outside Hopper */
    {
        kind: "warning"
        text: root.propertiesModel.changedOnDisk ? qsTr("server.properties changed outside Hopper.") : ""

        StyledButton
        {
            text: qsTr("Reload")
            implicitWidth: 100
            secondary: true
            iconSource: "../../rsc/icons/refresh.svg"
            iconSize: 14
            onClicked: root.propertiesModel.reload()

            StyledToolTip
            {
                visible: parent.hovered
                text: qsTr("Discard edits and reload from disk")
            }
        }
    }

    ScrollView
    {
        id: scrollView
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: root.propertiesModel.exists
        clip: true
        contentWidth: availableWidth

        StyledColumnLayout
        {
            width: parent.width
            spacing: ThemeManager.contentSpacingPx * 1.5

            Repeater /* One Card Per Category */
            {
                id: cardRepeater
                model: root.propertiesModel.categories

                PropertyCategoryCard
                {
                    required property string modelData
                    propertiesModel: root.propertiesModel
                    category: modelData
                    iconSource: root._categoryIcon(modelData)
                    filterText: toolbar.text
                }
            }

            StyledText /* No Matches */
            {
                Layout.fillWidth: true
                visible: allMatches.count === 0 && toolbar.text.length > 0
                horizontalAlignment: Text.AlignHCenter
                color: ThemeManager.contrastDull
                text: qsTr("No matches for “%1”").arg(toolbar.text)
            }
        }
    }

    Item /* Missing File */
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: !root.propertiesModel.exists

        StyledColumnLayout
        {
            anchors.centerIn: parent
            width: Math.min(parent.width, 320)
            spacing: ThemeManager.contentSpacingPx

            SvgIcon
            {
                Layout.alignment: Qt.AlignHCenter
                size: 28
                color: ThemeManager.contrastDull
                source: "../../rsc/icons/fileText.svg"
            }

            StyledText
            {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                font: ThemeManager.subheadingFont
                color: ThemeManager.contrast
                text: qsTr("No server.properties yet")
            }

            StyledText
            {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                color: ThemeManager.contrastDull
                text: qsTr("Created on first start")
            }
        }
    }
}
