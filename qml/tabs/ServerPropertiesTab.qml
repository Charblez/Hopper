//---------------------------------------------------------------------------
// Filename: ServerPropertiesTab.qml
// Author: Charles Bassani
// Description: Edits a server's server.properties
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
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
    readonly property int _barHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function save()
    {
        _saveFailed = !serverProperties.save()
        _feedback = _saveFailed ? serverProperties.errorText
                  : _running ? qsTr("Saved. Restart to apply.")
                  : qsTr("Saved")
    }

    function revert()
    {
        serverProperties.revert()
        _feedback = ""
        _saveFailed = false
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
        onDirtyChanged: if(dirty) root._feedback = ""
    }

    ServerPropertiesFilterProxyModel /* All Matches */
    {
        id: allMatches
        sourceModel: serverProperties
        filterText: searchField.text
        hiddenKeys: ["motd"]
    }

    StyledRowLayout /* Search & Save */
    {
        Layout.fillWidth: true
        visible: serverProperties.exists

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
            placeholderText: qsTr("Search properties")
        }

        StyledText
        {
            color: root._saveFailed ? ThemeManager.bad : ThemeManager.contrastDull
            text: root.dirty && !root._saveFailed ? qsTr("Unsaved changes") : root._feedback
        }

        StyledButton
        {
            text: qsTr("Revert")
            secondary: true
            implicitHeight: root._barHeight
            radius: ThemeManager.outerRadiusPx
            backgroundColor: ThemeManager.surface1
            backgroundColorHovered: ThemeManager.surface1
            borderColor: ThemeManager.surface2
            enabled: root.dirty || root._saveFailed
            onClicked: root.revert()
        }

        StyledButton
        {
            text: qsTr("Save")
            implicitHeight: root._barHeight
            radius: ThemeManager.outerRadiusPx
            enabled: root.dirty
            onClicked: root.save()
        }
    }

    FeedbackBanner /* Missing File */
    {
        text: !serverProperties.exists ? qsTr("server.properties is created the first time the server starts.") : ""
    }

    FeedbackBanner /* Changed Outside Hopper */
    {
        kind: "warning"
        text: serverProperties.changedOnDisk ? qsTr("server.properties changed outside Hopper.") : ""

        StyledButton
        {
            text: qsTr("Discard and reload")
            implicitWidth: 150
            secondary: true
            onClicked: serverProperties.reload()
        }
    }

    ScrollView
    {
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
                model: serverProperties.categories

                DashboardCard
                {
                    required property string modelData
                    visible: categoryProxy.count > 0
                    title: modelData

                    ServerPropertiesFilterProxyModel
                    {
                        id: categoryProxy
                        sourceModel: serverProperties
                        category: modelData
                        filterText: searchField.text
                        hiddenKeys: ["motd"]
                    }

                    Repeater
                    {
                        model: categoryProxy

                        PropertyEditorRow
                        {
                            propertiesModel: serverProperties
                            key: model.key
                            label: model.label
                            tooltip: model.description.length > 0 ? model.description + "\n" + model.key : model.key
                            type: model.type
                            options: model.options
                            minimum: model.minimum
                            maximum: model.maximum
                            value: model.value
                            modified: model.modified
                        }
                    }
                }
            }

            StyledText /* No Matches */
            {
                Layout.fillWidth: true
                visible: allMatches.count === 0 && searchField.text.length > 0
                horizontalAlignment: Text.AlignHCenter
                color: ThemeManager.contrastDull
                text: qsTr("No properties match “%1”.").arg(searchField.text)
            }
        }
    }

    VerticalSpacer { visible: !serverProperties.exists }
}
