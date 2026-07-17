//---------------------------------------------------------------------------
// Filename: Main.qml
// Author: Charles Bassani
// Description: Main qml form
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
ApplicationWindow
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    width: 640
    height: 480
    visible: true
    title: qsTr("Hello World")

    background: Rectangle
    {
        color: ThemeManager.surface0
    }

    VersionListFilterProxyModel
    {
        id: filteredModel
        sourceModel: VersionManifestManager.versionListModel
        filterText: searchBox.text
        showSnapshots: snapshotToggle.checked
    }

    ColumnLayout
    {
        anchors.fill: parent
        RowLayout
        {
            TextField
            {
                id: searchBox
                placeholderText: "Find Version"
            }

            StyledCheckBox
            {
                id: snapshotToggle
                backgroundColor: ThemeManager.primary0
                iconColor: ThemeManager.contrast
                implicitWidth: 50
            }
        }

        ListView
        {
            id: list
            Component.onCompleted: VersionManifestManager.selectVersionList(FlavorInfo.VANILLA)
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: filteredModel
            clip: true

            displaced: Transition
            {
                NumberAnimation { properties: "x,y"; duration: 300; easing.type: Easing.OutQuad }
            }

            add: Transition
            {
                SequentialAnimation
                {
                    PropertyAction
                    {
                        property: "opacity"
                        value: 0.0
                    }

                    PauseAnimation
                    {
                        duration: 300
                    }

                    NumberAnimation
                    {
                        property: "opacity"
                        from: 0.0
                        to: 1.0
                        duration: 100
                    }
                }
            }

            delegate: Text
            {
                required property var versionInfo

                width: list.width
                text: versionInfo.version
                color: ThemeManager.primary0
            }
        }
    }
}
