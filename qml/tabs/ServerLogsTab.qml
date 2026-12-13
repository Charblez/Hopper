//---------------------------------------------------------------------------
// Filename: ServerLogsTab.qml
// Author: Charles Bassani
// Description: Browses and filters a server's log files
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
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function updateLevels()
    {
        logDocument.levels = (infoCB.checked ? ServerLogDocument.LEVEL_INFO : 0)
                             | (warnCB.checked ? ServerLogDocument.LEVEL_WARN : 0)
                             | (errorCB.checked ? ServerLogDocument.LEVEL_ERROR : 0)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverLogsTab"

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerLogFilesModel
    {
        id: filesModel
        server: root.server
    }

    ServerFileLocationsModel
    {
        id: locationsModel
        server: root.server
    }

    ServerLogDocument
    {
        id: logDocument
        filePath: fileCombo.currentValue ?? ""
        searchText: searchField.text
    }


    StyledRowLayout /* File & Filters */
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
            placeholderText: qsTr("Search log")
        }

        StyledButton
        {
            text: qsTr("Open folder")
            secondary: true
            onClicked: locationsModel.open("logs")
        }
    }

    StyledRowLayout /* Levels */
    {
        Layout.fillWidth: true

        StyledCheckBox { id: infoCB; checked: true; onToggled: root.updateLevels() }
        StyledText { text: qsTr("Info") }

        StyledCheckBox { id: warnCB; checked: true; onToggled: root.updateLevels() }
        StyledText { text: qsTr("Warnings"); color: ThemeManager.warning }

        StyledCheckBox { id: errorCB; checked: true; onToggled: root.updateLevels() }
        StyledText { text: qsTr("Errors"); color: ThemeManager.bad }

        HorizontalSpacer {}

        StyledText /* Line Count */
        {
            color: ThemeManager.contrastDull
            font.pixelSize: 12
            text: logDocument.totalLines === 0 ? ""
                  : (logDocument.shownLines === logDocument.totalLines
                     ? qsTr("%1 lines").arg(logDocument.totalLines)
                     : qsTr("%1 of %2 lines").arg(logDocument.shownLines).arg(logDocument.totalLines))
                    + (logDocument.truncated ? qsTr(" (most recent part)") : "")
        }
    }

    LogTextView
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        text: logDocument.text
        placeholderText: filesModel.count === 0 ? qsTr("No logs yet. They appear after the server's first start.")
                         : logDocument.errorText.length > 0 ? logDocument.errorText
                         : logDocument.totalLines > 0 ? qsTr("No lines match these filters.")
                         : qsTr("This log is empty.")
    }
}
