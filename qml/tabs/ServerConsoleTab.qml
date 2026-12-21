//---------------------------------------------------------------------------
// Filename: ServerConsoleTab.qml
// Author: Charles Bassani
// Description: Live colorized server console with filtering and smart
//              parameter-aware command autofill
//---------------------------------------------------------------------------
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
    required property Server server

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _running: server.status === Server.RUNNING
    readonly property bool _busy: server.status === Server.STARTING || server.status === Server.STOPPING
    readonly property int _barHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias _suggestions: commandBar.suggestions

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function updateLevels()
    {
        consoleDoc.levels = (filterButton.showInfo ? ConsoleDocument.LEVEL_INFO : 0)
                            | (filterButton.showWarn ? ConsoleDocument.LEVEL_WARN : 0)
                            | (filterButton.showError ? ConsoleDocument.LEVEL_ERROR : 0)
    }

    function resetFilters()
    {
        searchField.text = ""
        filterButton.showInfo = true
        filterButton.showWarn = true
        filterButton.showError = true
        updateLevels()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverConsoleTab"
    spacing: ThemeManager.contentSpacingPx

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ConsoleDocument
    {
        id: consoleDoc
        server: root.server
        searchText: searchField.text
    }

    StyledRowLayout /* Search & Level Filter */
    {
        Layout.fillWidth: true
        spacing: ThemeManager.contentSpacingPx

        StyledTextField
        {
            id: searchField
            objectName: "consoleSearchField"
            Layout.fillWidth: true
            implicitHeight: root._barHeight
            radius: ThemeManager.outerRadiusPx
            backgroundColor: ThemeManager.surface1
            borderColor: ThemeManager.surface2
            iconSourceEmpty: "../../rsc/icons/search.svg"
            placeholderText: qsTr("Search")
        }

        StyledText
        {
            visible: searchField.text.length > 0
            font: ThemeManager.captionFont
            color: ThemeManager.contrastDull
            text: qsTr("%1 matches").arg(consoleDoc.matchCount)
        }

        LevelFilterButton
        {
            id: filterButton
            objectName: "consoleFilterButton"
            namePrefix: "console"
            implicitHeight: root._barHeight
            radius: ThemeManager.outerRadiusPx
            warnCount: consoleDoc.warnCount
            errorCount: consoleDoc.errorCount
            onLevelsToggled: root.updateLevels()
        }
    }

    ConsoleOutputView
    {
        id: outputView
        Layout.fillWidth: true
        Layout.fillHeight: true
        document: consoleDoc
        searchText: searchField.text
        offline: !root._running && !root._busy
        filterActive: searchField.text.length > 0 || filterButton.filtering
        onResetFiltersRequested: root.resetFilters()
    }

    ConsoleCommandBar
    {
        id: commandBar
        Layout.fillWidth: true
        server: root.server
        running: root._running
        busy: root._busy
        onCommandSent: outputView.scrollToEnd()
    }
}
