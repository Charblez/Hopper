//---------------------------------------------------------------------------
// Filename: AppContent.qml
// Author: Charles Bassani
// Description: Created only after the startup worker has returned the managers
//              and their models to the UI thread.
//---------------------------------------------------------------------------
import Hopper 1.0
import QtQuick
import QtQuick.Controls.Basic

Item
{
    property alias sideBar: sideBar
    readonly property UnsavedEdits edits: stackView.currentItem ? (stackView.currentItem.edits ?? null) : null

    //Runs proceed once nothing is unsaved; returns whether it ran right away
    function guardEdits(proceed) { return unsavedChanges.guard(edits, proceed) }

    StackView
    {
        id: stackView
        anchors.top: parent.top
        anchors.left: sideBar.right
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        initialItem: "../pages/HomePage.qml"

        replaceEnter: Transition
        {
            PropertyAction { property: "z"; value: 1 }
            NumberAnimation
            {
                property: "opacity"
                from: 0.0
                to: 1.0
                duration: ThemeManager.transitionTime * 2
                easing.type: Easing.OutCubic
            }
        }

        replaceExit: Transition
        {
            PropertyAction { property: "z"; value: 0 }
            PauseAnimation { duration: ThemeManager.transitionTime * 2 }
        }
    }

    SideBar
    {
        id: sideBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        stackView: stackView
        unsavedChanges: unsavedChanges
        iconTransition: iconTransition
    }

    ServerIconTransition
    {
        id: iconTransition
        anchors.fill: parent
        targetContainer: stackView
    }

    UnsavedChangesPopup { id: unsavedChanges }

    NotificationOverlay
    {
        anchors.fill: parent
    }
}
