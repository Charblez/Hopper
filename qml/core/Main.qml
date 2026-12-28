//---------------------------------------------------------------------------
// Filename: Main.qml
// Author: Charles Bassani
// Description: Application shell and startup gate
//---------------------------------------------------------------------------
import Hopper 1.0
import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow
{
    id: window
    width: 960
    height: 720
    minimumWidth: 960
    minimumHeight: 720
    visible: true
    title: qsTr("Hopper Server Manager")
    color: "#111315"
    onClosing: function(close) {
        if(leaving || !Bootstrapper.ready) return
        if(SettingsManager.hideToTray())
            close.accepted = false
        else if(hasUnsavedEdits)
        {
            close.accepted = false
            mainContent.guardEdits(() => { leaving = true; window.close() })
        }
    }

    // Read by the tray's Quit, which has to show the window to ask about them.
    readonly property bool hasUnsavedEdits: mainContent !== null && mainContent.edits !== null && mainContent.edits.dirty
    property bool leaving: false

    // Preserve the window API used by navigation and popup blur effects.
    readonly property Item mainContent: contentLoader.item
    readonly property Item sideBar: contentLoader.item ? contentLoader.item.sideBar : null

    Loader
    {
        id: contentLoader
        anchors.fill: parent
        active: Bootstrapper.ready
        asynchronous: true
        source: "AppContent.qml"
        onStatusChanged:
        {
            if (status === Loader.Error)
                console.error("Failed to load application interface:", source)
        }
    }

    LoadingPage
    {
        anchors.fill: parent
        visible: contentLoader.status !== Loader.Ready
        percentage: Bootstrapper.ready ? 100 : Bootstrapper.percentage
        statusText: Bootstrapper.ready ? qsTr("Opening Hopper") : Bootstrapper.statusText
        errorText: contentLoader.status === Loader.Error
                   ? qsTr("Could not open the application interface.") : Bootstrapper.errorText
    }

    // Start only after the first frame so even a cold startup has a visible UI.
    property bool startupRequested: false
    onFrameSwapped:
    {
        if (!startupRequested)
        {
            startupRequested = true
            Qt.callLater(Bootstrapper.boot)
        }
    }
}
