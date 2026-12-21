//---------------------------------------------------------------------------
// Filename: ModDownloadProgress.qml
// Author: Charles Bassani
// Description: Progress card shown while mods or plugins download, bound to
//              a ModManager's install counters
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ContainerRect
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property ModManager manager: null
    property string contentPlural: qsTr("Mods")
    property string contentPluralLower: qsTr("mods")

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool installing: manager ? manager.installActive : false
    readonly property int _completed: manager ? manager.installCompleted : 0
    readonly property int _total: manager ? manager.installTotal : 0
    readonly property string _currentName: manager ? manager.installCurrentName : ""
    readonly property bool _modpack: manager ? manager.modpackActive : false
    property bool _showFinished: false

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitWidth: 320
    implicitHeight: progressColumn.implicitHeight + ThemeManager.contentSpacingPx * 3
    border.color: ThemeManager.primary0
    visible: opacity > 0.01
    opacity: (installing || _showFinished) ? 1.0 : 0.0

    onInstallingChanged:
    {
        if(!installing && _completed > 0)
        {
            _showFinished = true
            finishedLinger.restart()
        }
    }

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on opacity { StyledNumberAnimation {} }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Timer
    {
        id: finishedLinger
        interval: 2600
        onTriggered: root._showFinished = false
    }

    StyledColumnLayout
    {
        id: progressColumn
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx * 1.5
        spacing: 6

        StyledRowLayout
        {
            Layout.fillWidth: true

            StyledText /* Title */
            {
                Layout.fillWidth: true
                text: root.installing ? (root._modpack ? qsTr("Installing modpack")
                                                       : qsTr("Downloading %1").arg(root.contentPluralLower))
                                   : qsTr("%1 downloaded").arg(root.contentPlural)
            }

            StyledText /* Count */
            {
                text: root._completed + " / " + Math.max(root._total, root._completed)
                color: ThemeManager.contrastDull
                font: ThemeManager.captionFont
            }
        }

        StyledText /* Current File */
        {
            Layout.fillWidth: true
            text: root.installing && root._currentName.length > 0 ? root._currentName : " "
            textFormat: Text.PlainText
            color: ThemeManager.contrastDull
            font: ThemeManager.captionFont
        }

        Rectangle /* Progress Track */
        {
            Layout.fillWidth: true
            implicitHeight: 4
            radius: 2
            color: ThemeManager.surface3

            Rectangle /* Progress Fill */
            {
                height: parent.height
                radius: parent.radius
                width: parent.width * (root._total > 0 ? Math.min(1, root._completed / root._total) : 0)
                color: root.installing ? ThemeManager.primary0 : ThemeManager.good

                Behavior on width { StyledNumberAnimation {} }
                Behavior on color { StyledColorAnimation {} }
            }
        }
    }
}
