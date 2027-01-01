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
    property bool active: true

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _running: server.status === Server.RUNNING
    readonly property bool _busy: server.status === Server.STARTING || server.status === Server.STOPPING

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias _suggestions: commandBar.suggestions

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _syncActive()
    {
        if("active" in consoleDoc) consoleDoc.active = root.active
    }

    function updateLevels()
    {
        consoleDoc.levels = (filterButton.showInfo ? ConsoleDocument.LEVEL_INFO : 0)
                            | (filterButton.showWarn ? ConsoleDocument.LEVEL_WARN : 0)
                            | (filterButton.showError ? ConsoleDocument.LEVEL_ERROR : 0)
    }

    function resetFilters()
    {
        toolbar.text = ""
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
    onActiveChanged: root._syncActive()
    Component.onCompleted: root._syncActive()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ConsoleDocument
    {
        id: consoleDoc
        server: root.server
        searchText: toolbar.text
    }

    PageToolbar
    {
        id: toolbar
        searchName: "consoleSearchField"
        resultText: text.length > 0 ? qsTr("%1 matches").arg(consoleDoc.matchCount) : ""

        LevelFilterButton
        {
            id: filterButton
            objectName: "consoleFilterButton"
            namePrefix: "console"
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
        searchText: toolbar.text
        offline: !root._running && !root._busy
        filterActive: toolbar.text.length > 0 || filterButton.filtering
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
