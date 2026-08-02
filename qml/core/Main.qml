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

    ColumnLayout
    {
        anchors.fill: parent
        ListView
        {
            id: listview
            model: ServerManager.serverListModel

            Layout.fillWidth: true
            Layout.fillHeight: true

            delegate: RowLayout
            {
                required property string name
                required property FlavorInfo flavorInfo
                required property VersionInfo versionInfo
                required property string id
                required property int status
                width: listview.width

                Text
                {
                    text: name
                    color: ThemeManager.primary0
                }

                Text
                {
                    text: versionInfo.version
                    color: ThemeManager.primary0
                }

                StyledButton
                {
                    text: "Start Server"
                    backgroundColor: ThemeManager.primary0
                    contentColor: ThemeManager.contrast

                    onClicked:
                    {
                        ServerManager.startServer(id)
                    }
                }

                StyledButton
                {
                    text: "Stop Server"
                    backgroundColor: ThemeManager.primary0
                    contentColor: ThemeManager.contrast

                    onClicked:
                    {
                        ServerManager.stopServer(id)
                    }
                }

                StyledButton
                {
                    text: "Test Copy"
                    backgroundColor: ThemeManager.primary0
                    contentColor: ThemeManager.contrast

                    onClicked:
                    {
                        ServerManager.createServer("QML Creation",
                                                   versionInfo,
                                                   flavorInfo)
                    }
                }

                Connections
                {
                    target: ServerManager
                    function onStdOutReady(sentId, data)
                    {
                        if(sentId === id)
                        {
                            console.log(data)
                        }
                    }

                    function onPendingEULASignage(sentId)
                    {
                        if(sentId === id)
                        {
                            console.log("pending signage")
                            // ServerManager.signServerEULA(id)
                        }
                    }
                }
            }
        }
    }

    // VersionListFilterProxyModel
    // {
    //     id: filteredModel
    //     sourceModel: VersionManifestManager.versionListModel
    //     filterText: searchBox.text
    //     showSnapshots: snapshotToggle.checked
    // }

    // ColumnLayout
    // {
    //     anchors.fill: parent
    //     RowLayout
    //     {
    //         TextField
    //         {
    //             id: searchBox
    //             placeholderText: "Find Version"
    //         }

    //         StyledCheckBox
    //         {
    //             id: snapshotToggle
    //             backgroundColor: ThemeManager.primary0
    //             iconColor: ThemeManager.contrast
    //             implicitWidth: 50
    //         }
    //     }

    //     ListView
    //     {
    //         id: list
    //         Component.onCompleted: VersionManifestManager.selectVersionList(FlavorInfo.VANILLA)
    //         Layout.fillWidth: true
    //         Layout.fillHeight: true
    //         model: filteredModel
    //         clip: true

    //         displaced: Transition
    //         {
    //             NumberAnimation { properties: "x,y"; duration: 300; easing.type: Easing.OutQuad }
    //         }

    //         add: Transition
    //         {
    //             SequentialAnimation
    //             {
    //                 PropertyAction
    //                 {
    //                     property: "opacity"
    //                     value: 0.0
    //                 }

    //                 PauseAnimation
    //                 {
    //                     duration: 300
    //                 }

    //                 NumberAnimation
    //                 {
    //                     property: "opacity"
    //                     from: 0.0
    //                     to: 1.0
    //                     duration: 100
    //                 }
    //             }
    //         }

    //         delegate: Text
    //         {
    //             required property var versionInfo

    //             width: list.width
    //             text: versionInfo.version
    //             color: ThemeManager.primary0
    //         }
    //     }
    // }
}
