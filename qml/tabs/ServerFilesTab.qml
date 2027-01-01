//---------------------------------------------------------------------------
// Filename: ServerFilesTab.qml
// Author: Charles Bassani
// Description: Quick access to a server's folders plus a log file viewer
//              with search and level filtering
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
    // Functions
    //-----------------------------------------------------------------------
    function _syncActive()
    {
        if("active" in logDocument) logDocument.active = root.active
    }

    function showFeedback(message, good)
    {
        NotificationManager.show(message, good ? "good" : "bad")
    }

    function copyPath(key)
    {
        if(locationsModel.copyPath(key))
            root.showFeedback(qsTr("Path copied"), true)
    }

    function updateLevels()
    {
        logDocument.levels = (levelFilter.showInfo ? ServerLogDocument.LEVEL_INFO : 0)
                             | (levelFilter.showWarn ? ServerLogDocument.LEVEL_WARN : 0)
                             | (levelFilter.showError ? ServerLogDocument.LEVEL_ERROR : 0)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverFilesTab"
    onActiveChanged: root._syncActive()
    Component.onCompleted: root._syncActive()

    //-----------------------------------------------------------------------
    // Models
    //-----------------------------------------------------------------------
    ServerFileLocationsModel
    {
        id: locationsModel
        server: root.server
        onOpenFailed: (reason) => root.showFeedback(reason, false)
    }

    ServerLogFilesModel
    {
        id: filesModel
        server: root.server
    }

    ServerLogDocument
    {
        id: logDocument
        filePath: fileCombo.currentValue ?? ""
        searchText: toolbar.text
    }

    //-----------------------------------------------------------------------
    // Folder Chips
    //-----------------------------------------------------------------------
    Flow
    {
        Layout.fillWidth: true
        spacing: 6

        Repeater
        {
            model: locationsModel

            StyledButton /* Folder Chip */
            {
                id: chip
                implicitWidth: implicitContentWidth + 24
                implicitHeight: 28
                secondary: true
                text: model.label
                iconSource: "../../rsc/icons/folder.svg"
                iconSize: 14
                backgroundColor: ThemeManager.surface1
                backgroundColorHovered: ThemeManager.surface2
                borderColor: ThemeManager.surface2
                contentColor: ThemeManager.contrastDull
                enabled: model.exists || model.creatable
                onClicked: locationsModel.open(model.key)

                TapHandler /* Right-Click Copies Path */
                {
                    acceptedButtons: Qt.RightButton
                    onTapped: root.copyPath(model.key)
                }

                StyledToolTip
                {
                    visible: chip.hovered
                    text: (model.exists ? model.path : qsTr("Not created yet"))
                          + "\n" + model.description
                          + "\n" + qsTr("Right-click to copy path")
                }
            }
        }
    }

    //-----------------------------------------------------------------------
    // Log Viewer
    //-----------------------------------------------------------------------
    StyledColumnLayout
    {
        id: logsSection
        objectName: "serverLogsTab"
        Layout.fillWidth: true
        Layout.fillHeight: true

        PageToolbar
        {
            id: toolbar
            searchName: "logsSearchField"
            resultText: logDocument.totalLines === 0 ? ""
                        : logDocument.shownLines === logDocument.totalLines
                          ? qsTr("%1 lines").arg(logDocument.totalLines)
                          : qsTr("%1 of %2 lines").arg(logDocument.shownLines).arg(logDocument.totalLines)

            leading: StyledCombo
            {
                id: fileCombo
                objectName: "logFileCombo"
                Layout.preferredWidth: 240
                enabled: count > 0
                model: filesModel
                textRole: "name"
                valueRole: "path"

                selectedDelegate: StyledText
                {
                    text: fileCombo.currentText
                    verticalAlignment: Text.AlignVCenter
                }

                delegate: StyledComboItem
                {
                    required property string name
                    required property string size
                    required property string modified
                    required property int index
                    text: name
                    detail: modified + "  ·  " + size
                    selected: fileCombo.currentIndex === index
                }
            }

            SvgIcon /* Truncated Notice */
            {
                visible: logDocument.truncated
                size: 14
                source: "../../rsc/icons/alert.svg"
                color: ThemeManager.warning

                HoverHandler { id: truncatedHover }

                StyledToolTip
                {
                    visible: truncatedHover.hovered
                    text: qsTr("Showing the most recent part only")
                }
            }

            LevelFilterButton
            {
                id: levelFilter
                objectName: "logsFilterButton"
                namePrefix: "logs"
                onLevelsToggled: root.updateLevels()
            }
        }

        LogTextView
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            text: logDocument.text
            placeholderText: filesModel.count === 0 ? qsTr("No logs yet")
                             : logDocument.errorText.length > 0 ? logDocument.errorText
                             : logDocument.totalLines > 0 ? qsTr("No matching lines")
                             : qsTr("Empty log")
        }
    }
}
