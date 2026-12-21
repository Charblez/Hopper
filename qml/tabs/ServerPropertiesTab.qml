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
    required property Server server
    readonly property bool dirty: serverProperties.dirty

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _running: server.status === Server.RUNNING
                                     || server.status === Server.STARTING
    property string _feedback: ""
    property bool _saveFailed: false
    property bool _showSaved: false
    readonly property int _barHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx
    readonly property bool _saveBarShown: serverProperties.exists
                                          && (dirty || _saveFailed || _showSaved)
    property real _saveBarReveal: _saveBarShown ? 1.0 : 0.0
    Behavior on _saveBarReveal { StyledNumberAnimation {} }

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function save()
    {
        _saveFailed = !serverProperties.save()
        _feedback = _saveFailed ? serverProperties.errorText
                  : _running ? qsTr("Saved · restart to apply")
                  : qsTr("Saved")
        _showSaved = !_saveFailed
        if(_showSaved) savedTimer.restart()
    }

    function revert()
    {
        serverProperties.revert()
        _feedback = ""
        _saveFailed = false
        _showSaved = false
    }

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
    spacing: ThemeManager.contentSpacingPx * 2

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerPropertiesModel
    {
        id: serverProperties
        server: root.server
        onDirtyChanged:
        {
            if(!dirty) return
            root._feedback = ""
            root._showSaved = false
        }
    }

    Timer /* Hides The Save Bar After "Saved" */
    {
        id: savedTimer
        interval: 2000
        onTriggered: root._showSaved = false
    }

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
        sourceModel: serverProperties
        filterText: searchField.text
        hiddenKeys: ["motd"]
    }

    StyledColumnLayout /* Search & Jump Chips */
    {
        Layout.fillWidth: true
        visible: serverProperties.exists
        spacing: ThemeManager.contentSpacingPx

        //Matches the tab bar: same surface and height
        StyledTextField
        {
            id: searchField
            objectName: "propertiesSearch"
            Layout.fillWidth: true
            implicitHeight: root._barHeight
            radius: ThemeManager.outerRadiusPx
            backgroundColor: ThemeManager.surface1
            borderColor: ThemeManager.surface2
            iconSourceEmpty: "../../rsc/icons/search.svg"
            placeholderText: qsTr("Search")
        }

        Flow /* Jump Chips */
        {
            Layout.fillWidth: true
            spacing: ThemeManager.contentSpacingPx * 0.75

            Repeater
            {
                model: serverProperties.categories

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
                        sourceModel: serverProperties
                        category: chip.modelData
                        filterText: searchField.text
                        hiddenKeys: ["motd"]
                    }
                }
            }
        }
    }

    FeedbackBanner /* Changed Outside Hopper */
    {
        kind: "warning"
        text: serverProperties.changedOnDisk ? qsTr("server.properties changed outside Hopper.") : ""

        StyledButton
        {
            text: qsTr("Reload")
            implicitWidth: 100
            secondary: true
            iconSource: "../../rsc/icons/refresh.svg"
            iconSize: 14
            onClicked: serverProperties.reload()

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
        visible: serverProperties.exists
        clip: true
        contentWidth: availableWidth

        StyledColumnLayout
        {
            width: parent.width
            spacing: ThemeManager.contentSpacingPx * 2

            Repeater /* One Card Per Category */
            {
                id: cardRepeater
                model: serverProperties.categories

                PropertyCategoryCard
                {
                    required property string modelData
                    propertiesModel: serverProperties
                    category: modelData
                    iconSource: root._categoryIcon(modelData)
                    filterText: searchField.text
                }
            }

            StyledText /* No Matches */
            {
                Layout.fillWidth: true
                visible: allMatches.count === 0 && searchField.text.length > 0
                horizontalAlignment: Text.AlignHCenter
                color: ThemeManager.contrastDull
                text: qsTr("No matches for “%1”").arg(searchField.text)
            }
        }
    }

    Item /* Missing File */
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: !serverProperties.exists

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

    //-----------------------------------------------------------------------
    // Save Bar (slides in while there are edits or save feedback)
    //-----------------------------------------------------------------------
    Item
    {
        id: saveBarSlot
        Layout.fillWidth: true
        Layout.preferredHeight: saveBar.implicitHeight * root._saveBarReveal
        //Root spacing is skipped once fully hidden
        visible: root._saveBarReveal > 0
        opacity: root._saveBarReveal
        clip: true

        SaveBar
        {
            id: saveBar
            objectName: "propertiesSaveBar"

            //Anchored to the slot's bottom so it slides up into view
            anchors.left: parent.left
            anchors.right: parent.right
            y: parent.height - height
            implicitHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx * 2
            height: implicitHeight

            accent: root._saveFailed ? ThemeManager.bad
                  : root.dirty ? ThemeManager.primary0
                  : ThemeManager.good
            messageColor: root._saveFailed ? ThemeManager.bad : ThemeManager.contrast
            message: root._saveFailed ? root._feedback
                   : root.dirty ? qsTr("Unsaved changes")
                   : root._feedback
            buttonsVisible: root.dirty || root._saveFailed
            saveEnabled: root.dirty
            saveButton.objectName: "propertiesSaveButton"
            onRevertRequested: root.revert()
            onSaveRequested: root.save()
        }
    }
}
