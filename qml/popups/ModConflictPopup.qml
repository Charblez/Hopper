//---------------------------------------------------------------------------
// Filename: ModConflictPopup.qml
// Author: Charles Bassani
// Description: Steps through colliding mods or plugins, keeping one of each
//              group and disabling or deleting the rest
//---------------------------------------------------------------------------
pragma ComponentBehavior: Bound

import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledPopup
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property ModManager manager: null
    property string contentSingularLower: qsTr("mod")

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property var _groups: []
    property int _index: 0
    property string _keepFile: ""
    property string _action: "disable"   //"disable" or "delete"

    readonly property var _group: (_index >= 0 && _index < _groups.length) ? _groups[_index] : []
    readonly property int _remaining: _groups.length - _index

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function start()
    {
        if(!root.manager) return
        root._groups = root.manager.installedModel.conflictGroups()
        root._index = 0
        root._primeSelection()
        if(root._groups.length === 0)
        {
            NotificationManager.show(qsTr("No conflicts to resolve."), "info")
            return
        }
        root.open()
    }

    function _primeSelection()
    {
        root._keepFile = root._group.length > 0 ? root._group[0].fileName : ""
        root._action = "disable"
    }

    //Re-reads after a change so resolved groups drop out
    function _advance()
    {
        root._groups = root.manager.installedModel.conflictGroups()
        root._index = 0
        if(root._groups.length === 0)
        {
            NotificationManager.show(qsTr("All conflicts resolved."), "good")
            root.close()
            return
        }
        root._primeSelection()
    }

    function _apply()
    {
        let others = []
        for(let i = 0; i < root._group.length; ++i)
        {
            const fileName = root._group[i].fileName
            if(fileName !== root._keepFile) others.push(fileName)
        }
        root.manager.resolveConflict(root._keepFile, others, root._action)
        root._advance()
    }

    //Leaves this group untouched
    function _skip()
    {
        if(root._index + 1 < root._groups.length)
        {
            root._index += 1
            root._primeSelection()
        }
        else root.close()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    width: Math.min(560, parent ? parent.width - 80 : 560)
    height: Math.min(560, parent ? parent.height - 80 : 560)
    padding: ThemeManager.contentSpacingPx * 2
    closePolicy: Popup.CloseOnEscape

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: StyledColumnLayout
    {
        StyledRowLayout /* Title & Close */
        {
            Layout.fillWidth: true

            StyledColumnLayout
            {
                Layout.fillWidth: true
                spacing: 4

                StyledText
                {
                    text: qsTr("Resolve Conflicts")
                    font: ThemeManager.headingFont
                }

                StyledText
                {
                    text: root._remaining > 0 ? qsTr("%n conflict(s) remaining", "", root._remaining) : ""
                    color: ThemeManager.contrastDull
                }
            }

            StyledButton
            {
                implicitWidth: ThemeManager.fieldHeightPx
                secondary: true
                iconSize: 16
                iconSource: "../../rsc/icons/cross.svg"
                onClicked: root.close()
            }
        }

        StyledText
        {
            Layout.fillWidth: true
            text: qsTr("Choose which %1 to keep. The others will be disabled or deleted.").arg(root.contentSingularLower)
            color: ThemeManager.contrastDull
            font: ThemeManager.bodyFont
            wrapMode: Text.WordWrap
        }

        ListView /* Conflicting Files */
        {
            id: memberList
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: ThemeManager.contentSpacingPx
            boundsBehavior: Flickable.StopAtBounds
            model: root._group

            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Rectangle
            {
                id: memberRow
                required property var modelData
                readonly property bool kept: root._keepFile === modelData.fileName

                width: memberList.width
                implicitHeight: 58
                radius: ThemeManager.innerRadiusPx
                color: ThemeManager.surface2
                border.width: ThemeManager.borderWidthPx
                border.color: kept ? ThemeManager.primary0 : ThemeManager.surface3

                Behavior on border.color { StyledColorAnimation {} }

                MouseArea
                {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root._keepFile = memberRow.modelData.fileName
                }

                StyledRowLayout
                {
                    anchors.fill: parent
                    anchors.leftMargin: ThemeManager.contentSpacingPx * 1.5
                    anchors.rightMargin: ThemeManager.contentSpacingPx * 1.5
                    spacing: ThemeManager.contentSpacingPx

                    Rectangle /* Radio Ring */
                    {
                        implicitWidth: 20
                        implicitHeight: 20
                        radius: 10
                        color: "transparent"
                        border.width: 2
                        border.color: memberRow.kept ? ThemeManager.primary0 : ThemeManager.surface3

                        Rectangle
                        {
                            anchors.centerIn: parent
                            width: 10
                            height: 10
                            radius: 5
                            visible: memberRow.kept
                            color: ThemeManager.primary0
                        }
                    }

                    StyledColumnLayout
                    {
                        Layout.fillWidth: true
                        spacing: 2

                        StyledText
                        {
                            Layout.fillWidth: true
                            text: memberRow.modelData.displayName
                                  + (memberRow.modelData.enabled ? "" : "  •  " + qsTr("disabled"))
                            textFormat: Text.PlainText
                        }

                        StyledText
                        {
                            Layout.fillWidth: true
                            text: (memberRow.modelData.version.length > 0 ? memberRow.modelData.version + "  •  " : "")
                                  + memberRow.modelData.fileName
                            textFormat: Text.PlainText
                            color: ThemeManager.contrastDull
                            font: ThemeManager.captionFont
                            elide: Text.ElideMiddle
                        }
                    }

                    StyledText
                    {
                        text: memberRow.kept ? qsTr("Keep") : ""
                        font: ThemeManager.captionFont
                    }
                }
            }
        }

        StyledRowLayout /* What Happens To The Others */
        {
            Layout.fillWidth: true

            StyledText
            {
                text: qsTr("Others:")
                color: ThemeManager.contrastDull
            }

            StyledButton
            {
                Layout.fillWidth: true
                secondary: root._action !== "disable"
                text: qsTr("Disable")
                onClicked: root._action = "disable"
            }

            StyledButton
            {
                Layout.fillWidth: true
                secondary: root._action !== "delete"
                backgroundColor: root._action === "delete" ? ThemeManager.bad : ThemeManager.surface2
                backgroundColorHovered: root._action === "delete" ? ThemeManager.danger : ThemeManager.surface2
                borderColorHovered: ThemeManager.danger
                text: qsTr("Delete")
                onClicked: root._action = "delete"
            }
        }

        StyledRowLayout /* Skip & Apply */
        {
            Layout.fillWidth: true

            StyledButton
            {
                implicitWidth: 110
                secondary: true
                text: qsTr("Skip")
                onClicked: root._skip()
            }

            HorizontalSpacer {}

            StyledButton
            {
                implicitWidth: 140
                enabled: root._keepFile.length > 0
                text: qsTr("Apply")
                onClicked: root._apply()
            }
        }
    }
}
