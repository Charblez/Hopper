//---------------------------------------------------------------------------
// Filename: ModInstalledView.qml
// Author: Charles Bassani
// Description: Installed mods or plugins with search, update check and a banner
//              for conflicts
//---------------------------------------------------------------------------
pragma ComponentBehavior: Bound

import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property ModManager manager
    property bool networkOnline: false
    property string contentPluralLower: qsTr("mods")

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property InstalledModsModel _installed: manager.installedModel

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal browseRequested()
    signal conflictReviewRequested()
    signal detailsRequested(var project)

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _conflictText()
    {
        const count = root._installed.conflictCount
        if(count <= 0) return ""
        return count === 1 ? qsTr("1 conflict between installed %1").arg(root.contentPluralLower)
                           : qsTr("%1 conflicts between installed %2").arg(count).arg(root.contentPluralLower)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    PageToolbar
    {
        id: toolbar
        searchName: "modsInstalledSearch"
        resultText: qsTr("%1 installed").arg(root._installed.totalCount)
        onTextChanged: root._installed.searchText = text

        IconButton /* Check Updates */
        {
            objectName: "modsCheckUpdatesButton"
            implicitWidth: ThemeManager.fieldHeightPx
            implicitHeight: ThemeManager.fieldHeightPx
            enabled: root.networkOnline
            spinning: root.manager.checkingUpdates
            iconSource: "../../rsc/icons/refresh.svg"
            toolTipText: root.manager.checkingUpdates ? qsTr("Checking for updates…")
                                                      : qsTr("Check for updates")
            onClicked: if(!root.manager.checkingUpdates) root.manager.checkForUpdates()
        }

        StyledButton /* Browse */
        {
            objectName: "modsAddButton"
            implicitWidth: 110
            enabled: root.networkOnline
            iconSize: 16
            iconSource: "../../rsc/icons/plus.svg"
            text: qsTr("Browse")
            onClicked: root.browseRequested()

            StyledToolTip
            {
                visible: parent.hovered
                text: qsTr("Find %1 to install").arg(root.contentPluralLower)
            }
        }
    }

    FeedbackBanner /* Conflicts */
    {
        objectName: "modsConflictBanner"
        kind: "warning"
        text: root._conflictText()

        StyledButton
        {
            objectName: "modsReviewConflictsButton"
            implicitWidth: 80
            implicitHeight: 28
            secondary: true
            backgroundColor: "transparent"
            backgroundColorHovered: ThemeManager.warningFill
            borderColor: ThemeManager.warning
            borderColorHovered: ThemeManager.warning
            contentColor: ThemeManager.warning
            contentColorHovered: ThemeManager.contrast
            text: qsTr("Review")
            onClicked: root.conflictReviewRequested()
        }
    }

    Item
    {
        Layout.fillWidth: true
        Layout.fillHeight: true

        RowListView
        {
            id: modList
            objectName: "modsInstalledList"
            anchors.fill: parent
            cacheBuffer: 240
            reuseItems: true
            model: root._installed

            remove: Transition
            {
                ParallelAnimation
                {
                    StyledNumberAnimation { property: "opacity"; from: 1; to: 0 }
                    StyledNumberAnimation { property: "x"; to: -18 }
                }
            }

            delegate: Item
            {
                id: modCell
                required property int index
                required property string fileName
                required property string displayName
                required property string version
                required property string author
                required property string iconUrl
                required property bool modEnabled
                required property bool hasUpdate
                required property bool conflict
                required property string latestVersionName

                width: modList.rowWidth
                implicitHeight: modRow.implicitHeight
                height: implicitHeight
                ListView.onPooled: modRow._confirmingDelete = false

                InstalledModRow
                {
                    id: modRow
                    anchors.fill: parent
                    displayName: modCell.displayName
                    version: modCell.version
                    author: modCell.author
                    iconUrl: modCell.iconUrl
                    modEnabled: modCell.modEnabled
                    hasUpdate: modCell.hasUpdate
                    conflict: modCell.conflict
                    latestVersionName: modCell.latestVersionName

                    onDetailsRequested: root.detailsRequested(root._installed.modAt(modCell.index))
                    onToggleRequested: (enable) => root.manager.setModEnabled(modCell.fileName, enable)
                    onUpdateRequested: root.manager.updateMod(modCell.fileName)
                    onDeleteRequested: root.manager.deleteMod(modCell.fileName)
                }
            }
        }

        EmptyState /* Empty State */
        {
            anchors.centerIn: parent
            visible: modList.count === 0
            iconSource: toolbar.text.length > 0 ? "../../rsc/icons/search.svg"
                                                        : "../../rsc/icons/puzzle.svg"
            message: toolbar.text.length > 0 ? qsTr("No matching %1").arg(root.contentPluralLower)
                                                     : qsTr("No %1 installed").arg(root.contentPluralLower)
        }
    }
}
