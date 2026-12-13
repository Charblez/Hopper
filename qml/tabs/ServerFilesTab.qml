//---------------------------------------------------------------------------
// Filename: ServerFilesTab.qml
// Author: Charles Bassani
// Description: Quick access to a server's folders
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
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property string _feedback: ""
    property bool _feedbackGood: true

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function showFeedback(message, good)
    {
        _feedback = message
        _feedbackGood = good
        feedbackTimer.restart()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverFilesTab"

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerFileLocationsModel
    {
        id: locationsModel
        server: root.server
        onOpenFailed: (reason) => root.showFeedback(reason, false)
    }

    Timer
    {
        id: feedbackTimer
        interval: 4000
        onTriggered: root._feedback = ""
    }

    ScrollView
    {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        StyledColumnLayout
        {
            width: parent.width


            FeedbackBanner
            {
                text: root._feedback
                kind: root._feedbackGood ? "good" : "bad"
            }

            DashboardCard
            {
                title: qsTr("Folders")

                Repeater
                {
                    model: locationsModel

                    SettingsField
                    {
                        label: model.label
                        tooltip: model.description

                        StyledText /* Path */
                        {
                            Layout.fillWidth: true
                            text: model.exists ? model.path : qsTr("Not created yet")
                            color: ThemeManager.contrastDull
                            font.family: ThemeManager.monoFont
                            font.pixelSize: 12
                            font.weight: Font.Normal
                            elide: Text.ElideMiddle
                        }

                        StyledButton
                        {
                            text: qsTr("Open")
                            implicitWidth: 80
                            secondary: true
                            enabled: model.exists || model.creatable
                            onClicked: locationsModel.open(model.key)
                        }

                        StyledButton
                        {
                            text: qsTr("Copy path")
                            implicitWidth: 100
                            secondary: true
                            onClicked:
                            {
                                if(locationsModel.copyPath(model.key))
                                    root.showFeedback(qsTr("Copied the %1 path.").arg(model.label.toLowerCase()), true)
                            }
                        }
                    }
                }
            }
        }
    }
}
