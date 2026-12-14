//---------------------------------------------------------------------------
// Filename: ServerFilesTab.qml
// Author: Charles Bassani
// Description: Quick access to a server's folders plus a log file viewer
//              with search and level filtering
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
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
    // Functions
    //-----------------------------------------------------------------------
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
        searchText: searchField.text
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

        StyledRowLayout /* File, Search & Filters */
        {
            Layout.fillWidth: true

            StyledCombo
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

            StyledTextField
            {
                id: searchField
                Layout.fillWidth: true
                iconSourceEmpty: "../../rsc/icons/search.svg"
                placeholderText: qsTr("Search")
            }

            StyledText /* Line Count */
            {
                visible: text.length > 0
                color: ThemeManager.contrastDull
                font.pixelSize: 12
                text: logDocument.totalLines === 0 ? ""
                      : (logDocument.shownLines === logDocument.totalLines
                         ? qsTr("%1 lines").arg(logDocument.totalLines)
                         : qsTr("%1 of %2 lines").arg(logDocument.shownLines).arg(logDocument.totalLines))
            }

            SvgIcon /* Truncated Notice */
            {
                size: 14
                source: logDocument.truncated ? "../../rsc/icons/alert.svg" : ""
                color: ThemeManager.warning

                HoverHandler { id: truncatedHover }

                StyledToolTip
                {
                    visible: truncatedHover.hovered
                    text: qsTr("Showing the most recent part only")
                }
            }

            LevelFilterButton /* Level Filter Button */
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
