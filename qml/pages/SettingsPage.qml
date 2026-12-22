//---------------------------------------------------------------------------
// Filename: SettingsPage.qml
// Author: Charles Bassani
// Description: Page for setting app settings
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    readonly property UnsavedEdits edits: unsavedEdits    //Checked before leaving the page

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    UnsavedEdits
    {
        id: unsavedEdits
        objectName: "settingsEdits"
        editors: [appTab, defaultsTab, networkTab]
        onSaved: NotificationManager.show(qsTr("Saved."), "good")
    }

    Rectangle /* Background */
    {
        anchors.fill: parent
        color: ThemeManager.surface0
    }

    ActiveFocusCatcher {}

    StyledColumnLayout
    {
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx

        ContainerRect /* Title & Tabs */
        {
            Layout.fillWidth: true
            implicitHeight: headerColumn.implicitHeight + ThemeManager.contentSpacingPx * 2

            StyledColumnLayout
            {
                id: headerColumn
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: ThemeManager.contentSpacingPx * 2
                anchors.bottomMargin: 0

                StyledText
                {
                    text: qsTr("Settings")
                    font: ThemeManager.titleFont
                }

                PageTabBar
                {
                    Layout.alignment: Qt.AlignHCenter
                    namePrefix: "settingsTab"
                    currentIndex: tabStack.currentIndex
                    onTabSelected: (index) => tabStack.currentIndex = index
                    tabs: [
                        { name: qsTr("App"), icon: "../../rsc/icons/window.svg" },
                        { name: qsTr("Defaults"), icon: "../../rsc/icons/sliders.svg" },
                        { name: qsTr("Network"), icon: "../../rsc/icons/globe.svg" }
                    ]
                }
            }
        }

        Item
        {
            Layout.fillWidth: true
            Layout.fillHeight: true

            PageColumn
            {
                StackLayout
                {
                    id: tabStack
                    objectName: "settingsTabs"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    AppSettingsTab { id: appTab; objectName: "appSettingsTab" }
                    DefaultsSettingsTab { id: defaultsTab; objectName: "defaultsSettingsTab" }
                    NetworkSettingsTab { id: networkTab; objectName: "networkSettingsTab" }
                }

                SaveBar { edits: unsavedEdits }
            }
        }
    }
}
