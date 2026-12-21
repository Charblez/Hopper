//---------------------------------------------------------------------------
// Filename: InstalledModRow.qml
// Author: Charles Bassani
// Description: Installed mod or plugin; update, enable switch and delete
//              appear on hover, with an inline confirmation for delete
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Rectangle
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string displayName: ""
    property string version: ""
    property string author: ""
    property string iconUrl: ""
    property bool modEnabled: true
    property bool hasUpdate: false
    property bool conflict: false
    property string latestVersionName: ""

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool _confirmingDelete: false
    readonly property bool _showActions: rowHover.hovered || _confirmingDelete

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal detailsRequested()
    signal toggleRequested(bool enable)
    signal updateRequested()
    signal deleteRequested()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function summaryText()
    {
        let parts = []
        parts.push(root.version.length > 0 ? root.version : qsTr("Unknown version"))
        if(root.author.length > 0) parts.push(qsTr("by %1").arg(root.author))
        if(!root.modEnabled) parts.push(qsTr("Disabled"))
        return parts.join("  •  ")
    }

    function _updateToolTip()
    {
        return root.latestVersionName.length > 0 ? qsTr("Update to %1").arg(root.latestVersionName)
                                                 : qsTr("Update available")
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: 64
    radius: ThemeManager.innerRadiusPx
    color: ThemeManager.surface1
    border.width: ThemeManager.borderWidthPx
    border.color: root.conflict ? ThemeManager.warning
                  : rowHover.hovered ? ThemeManager.primary0
                  : ThemeManager.surface2

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on border.color { StyledColorAnimation {} }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    HoverHandler { id: rowHover }

    Timer /* Delete Confirmation Window */
    {
        id: deleteConfirmTimer
        interval: 3000
        onTriggered: root._confirmingDelete = false
    }

    MouseArea /* Opens Details; the action buttons sit above it */
    {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: root.detailsRequested()
    }

    StyledRowLayout
    {
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx
        spacing: ThemeManager.contentSpacingPx * 1.5

        ServerIcon /* Project Icon */
        {
            Layout.preferredWidth: 44
            Layout.preferredHeight: 44
            Layout.alignment: Qt.AlignVCenter
            opacity: root.modEnabled ? 1.0 : 0.5
            source: root.iconUrl
            serverName: root.displayName
        }

        StyledColumnLayout /* Name & Summary */
        {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: 4

            StyledRowLayout
            {
                Layout.fillWidth: true
                spacing: 6

                StyledText /* Name */
                {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Math.ceil(implicitWidth)    //Fractions would elide or wrap it
                    text: root.displayName
                    textFormat: Text.PlainText
                    color: root.modEnabled ? ThemeManager.contrast : ThemeManager.contrastDull
                    font: ThemeManager.subheadingFont
                }

                Rectangle /* Update Dot */
                {
                    Layout.alignment: Qt.AlignVCenter
                    visible: root.hasUpdate
                    implicitWidth: 7
                    implicitHeight: 7
                    radius: 3.5
                    color: ThemeManager.primary0

                    HoverHandler { id: updateDotHover }

                    StyledToolTip
                    {
                        visible: updateDotHover.hovered
                        text: root._updateToolTip()
                    }
                }

                Item /* Conflict Marker */
                {
                    Layout.alignment: Qt.AlignVCenter
                    visible: root.conflict
                    implicitWidth: 14
                    implicitHeight: 14

                    SvgIcon
                    {
                        anchors.centerIn: parent
                        size: 14
                        source: "../../rsc/icons/alert.svg"
                        color: ThemeManager.warning
                    }

                    HoverHandler { id: conflictHover }

                    StyledToolTip
                    {
                        visible: conflictHover.hovered
                        text: qsTr("Conflicts with another file")
                    }
                }

                HorizontalSpacer {}
            }

            StyledText /* Version, Author & State */
            {
                Layout.fillWidth: true
                text: root.summaryText()
                textFormat: Text.PlainText
                color: ThemeManager.contrastDull
                font: ThemeManager.captionFont
            }
        }

        StyledRowLayout /* Actions */
        {
            Layout.alignment: Qt.AlignVCenter
            spacing: 4

            IconButton /* Update */
            {
                visible: root.hasUpdate
                iconSource: "../../rsc/icons/arrowUpCircle.svg"
                iconColor: ThemeManager.primary1
                iconColorHovered: ThemeManager.primary1
                backgroundColorHovered: ThemeManager.primaryFill
                toolTipText: root._updateToolTip()
                onClicked: root.updateRequested()
            }

            Button /* Enable Switch */
            {
                id: enableSwitch
                Layout.alignment: Qt.AlignVCenter
                Layout.leftMargin: 4
                Layout.rightMargin: 4
                implicitWidth: 30
                implicitHeight: 18
                padding: 0
                hoverEnabled: true
                focusPolicy: Qt.NoFocus
                opacity: root._showActions || !root.modEnabled ? 1.0 : 0.0
                enabled: opacity > 0.0
                onClicked: root.toggleRequested(!root.modEnabled)

                Behavior on opacity { StyledNumberAnimation {} }

                background: Rectangle /* Track */
                {
                    radius: height / 2
                    color: root.modEnabled ? ThemeManager.primary0 : ThemeManager.surface2
                    border.width: ThemeManager.borderWidthPx
                    border.color: enableSwitch.hovered ? ThemeManager.primary1
                                : root.modEnabled ? ThemeManager.primary0
                                : ThemeManager.surface3

                    Behavior on color { StyledColorAnimation {} }
                    Behavior on border.color { StyledColorAnimation {} }

                    Rectangle /* Knob */
                    {
                        width: parent.height - 6
                        height: width
                        radius: width / 2
                        y: 3
                        x: root.modEnabled ? parent.width - width - 3 : 3
                        color: root.modEnabled ? ThemeManager.contrast : ThemeManager.contrastDull

                        Behavior on x { StyledNumberAnimation {} }
                        Behavior on color { StyledColorAnimation {} }
                    }
                }

                contentItem: Item {}

                StyledToolTip
                {
                    visible: enableSwitch.hovered
                    text: root.modEnabled ? qsTr("Disable") : qsTr("Enable")
                }
            }

            IconButton /* Delete */
            {
                visible: !root._confirmingDelete
                opacity: root._showActions ? 1.0 : 0.0
                enabled: root._showActions
                iconSource: "../../rsc/icons/trash.svg"
                iconColorHovered: ThemeManager.bad
                backgroundColorHovered: ThemeManager.badFill
                toolTipText: qsTr("Delete")
                onClicked:
                {
                    root._confirmingDelete = true
                    deleteConfirmTimer.restart()
                }
            }

            StyledButton /* Delete Confirmation */
            {
                visible: root._confirmingDelete
                implicitHeight: 32
                implicitWidth: implicitContentWidth + 20
                iconSize: 14
                iconSource: "../../rsc/icons/trash.svg"
                text: qsTr("Delete?")
                backgroundColor: ThemeManager.bad
                backgroundColorHovered: ThemeManager.danger
                borderColor: backgroundColor
                borderColorHovered: ThemeManager.danger
                onClicked:
                {
                    deleteConfirmTimer.stop()
                    root._confirmingDelete = false
                    root.deleteRequested()
                }
            }
        }
    }
}
