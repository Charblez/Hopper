//---------------------------------------------------------------------------
// Filename: LevelFilterButton.qml
// Author: Charles Bassani
// Description: Compact log level filter button with a popover of
//              Info / Warn / Error toggles and optional count badges
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledButton
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property bool showInfo: true
    property bool showWarn: true
    property bool showError: true

    property int warnCount: 0
    property int errorCount: 0

    // Prefix for the popover's objectNames (e.g. "console" -> "consoleFilterInfo")
    property string namePrefix: ""

    readonly property bool filtering: !showInfo || !showWarn || !showError
    readonly property bool popupOpen: filterPopup.opened

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal levelsToggled()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitWidth: filterButtonContent.implicitWidth + 22
    secondary: true
    backgroundColor: ThemeManager.surface1
    backgroundColorHovered: ThemeManager.surface2
    borderColor: filterPopup.opened ? ThemeManager.primary0 : ThemeManager.surface2
    onClicked: filterPopup.opened ? filterPopup.close() : filterPopup.open()

    //-----------------------------------------------------------------------
    // Reusable Count Badge & Level Filter Row Components
    //-----------------------------------------------------------------------
    component CountBadge: Rectangle
    {
        property int count: 0
        property color textColor: ThemeManager.contrastDull
        property color fillColor: ThemeManager.surface2

        visible: count > 0
        implicitHeight: 16
        implicitWidth: Math.max(implicitHeight, badgeLabel.implicitWidth + 10)
        radius: implicitHeight / 2
        color: fillColor

        StyledText
        {
            id: badgeLabel
            anchors.centerIn: parent
            text: parent.count > 999 ? "999+" : String(parent.count)
            font.pixelSize: 10
            font.weight: Font.DemiBold
            color: parent.textColor
        }
    }

    component LevelRow: ItemDelegate
    {
        id: levelRow

        property bool active: true
        property string labelText: ""
        property int badgeCount: 0
        property color badgeColor: ThemeManager.contrastDull
        property color badgeFill: ThemeManager.surface1

        Layout.fillWidth: true
        implicitHeight: 30
        hoverEnabled: true
        focusPolicy: Qt.NoFocus
        padding: 0
        leftPadding: 8
        rightPadding: 8

        background: Rectangle
        {
            radius: ThemeManager.innerRadiusPx
            color: levelRow.hovered ? ThemeManager.surface1 : "transparent"

            Behavior on color { StyledColorAnimation {} }
        }

        contentItem: RowLayout
        {
            spacing: 8

            Rectangle /* Check Box */
            {
                Layout.alignment: Qt.AlignVCenter
                implicitWidth: 16
                implicitHeight: 16
                radius: 4
                color: levelRow.active ? ThemeManager.primaryFill : ThemeManager.surface1
                border.width: ThemeManager.borderWidthPx
                border.color: levelRow.active ? ThemeManager.primary0
                            : levelRow.hovered ? ThemeManager.primary0
                            : ThemeManager.surface3

                SvgIcon
                {
                    anchors.centerIn: parent
                    size: 11
                    source: levelRow.active ? "../../rsc/icons/check.svg" : ""
                    color: ThemeManager.primary1
                }
            }

            StyledText
            {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                text: levelRow.labelText
                font.pixelSize: 12
                color: levelRow.active ? ThemeManager.contrast : ThemeManager.contrastDull
            }

            CountBadge
            {
                Layout.alignment: Qt.AlignVCenter
                count: levelRow.badgeCount
                textColor: levelRow.badgeColor
                fillColor: levelRow.badgeFill
            }
        }
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledRowLayout
    {
        id: filterButtonContent
        anchors.centerIn: parent
        spacing: 6

        SvgIcon
        {
            Layout.alignment: Qt.AlignVCenter
            size: 16
            source: "../../rsc/icons/sliders.svg"
            color: root.hovered || filterPopup.opened ? ThemeManager.contrast
                 : ThemeManager.contrastDull
        }

        CountBadge
        {
            Layout.alignment: Qt.AlignVCenter
            count: root.warnCount
            textColor: ThemeManager.warning
            fillColor: ThemeManager.warningFill
        }

        CountBadge
        {
            Layout.alignment: Qt.AlignVCenter
            count: root.errorCount
            textColor: ThemeManager.bad
            fillColor: ThemeManager.badFill
        }
    }

    StyledToolTip
    {
        visible: root.hovered && !filterPopup.opened
        text: root.filtering ? qsTr("Level filter active") : qsTr("Filter by level")
    }

    Popup /* Level Filter Popover */
    {
        id: filterPopup
        objectName: root.namePrefix + "FilterPopup"
        x: root.width - width
        y: root.height + 6
        width: 200
        padding: 6
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        background: ContainerRect
        {
            color: ThemeManager.surface2
            border.color: ThemeManager.surface3
            radius: ThemeManager.outerRadiusPx
        }

        contentItem: ColumnLayout
        {
            spacing: 2

            LevelRow
            {
                objectName: root.namePrefix + "FilterInfo"
                labelText: qsTr("Info")
                active: root.showInfo
                onClicked: { root.showInfo = !root.showInfo; root.levelsToggled() }
            }

            LevelRow
            {
                objectName: root.namePrefix + "FilterWarn"
                labelText: qsTr("Warn")
                badgeCount: root.warnCount
                badgeColor: ThemeManager.warning
                badgeFill: ThemeManager.warningFill
                active: root.showWarn
                onClicked: { root.showWarn = !root.showWarn; root.levelsToggled() }
            }

            LevelRow
            {
                objectName: root.namePrefix + "FilterError"
                labelText: qsTr("Error")
                badgeCount: root.errorCount
                badgeColor: ThemeManager.bad
                badgeFill: ThemeManager.badFill
                active: root.showError
                onClicked: { root.showError = !root.showError; root.levelsToggled() }
            }
        }
    }
}
