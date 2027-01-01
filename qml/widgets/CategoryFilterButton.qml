//---------------------------------------------------------------------------
// Filename: CategoryFilterButton.qml
// Author: Charles Bassani
// Description: Compact category filter button with a popover of checkable
//              category rows, grouped by header, and a selection badge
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
StyledButton
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    //[{ name, displayName, header, headerName, iconUrl }]
    property var categories: []
    property var selected: []
    property bool loading: false

    // Prefix for the popover's objectNames (e.g. "mods" -> "modsCategoryPopup")
    property string namePrefix: ""

    readonly property bool filtering: selected.length > 0
    readonly property bool popupOpen: categoryPopup.opened

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _grouped: _headerCount() > 1

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal categoryToggled(string name)
    signal clearRequested()
    signal opening()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _headerCount()
    {
        let headers = []
        for(let i = 0; i < root.categories.length; ++i)
        {
            const header = root.categories[i].header || ""
            if(headers.indexOf(header) < 0) headers.push(header)
        }
        return headers.length
    }

    function _isSelected(name)
    {
        return root.selected.indexOf(name) >= 0
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    property bool _ready: false
    implicitWidth: Math.max(implicitHeight, filterButtonContent.implicitWidth + 20)
    Component.onCompleted: Qt.callLater(function() { root._ready = true })

    Behavior on implicitWidth
    {
        enabled: root._ready
        StyledNumberAnimation {}
    }
    secondary: true
    opacity: enabled ? 1.0 : 0.4
    backgroundColor: root.filtering ? ThemeManager.primaryFill : "transparent"
    backgroundColorHovered: root.filtering ? ThemeManager.primaryFill : ThemeManager.surface2
    backgroundColorDisabled: "transparent"
    borderColor: categoryPopup.opened || root.filtering ? ThemeManager.primary0 : "transparent"
    borderColorHovered: root.borderColor
    borderColorDisabled: "transparent"
    onClicked:
    {
        if(categoryPopup.opened)
        {
            categoryPopup.close()
            return
        }

        root.opening()
        categoryPopup.open()
    }

    //-----------------------------------------------------------------------
    // Reusable Count Badge & Category Row Components
    //-----------------------------------------------------------------------
    component CountBadge: Rectangle
    {
        property int count: 0

        visible: count > 0
        implicitHeight: 16
        implicitWidth: Math.max(implicitHeight, badgeLabel.implicitWidth + 10)
        radius: implicitHeight / 2
        color: ThemeManager.primaryFill

        StyledText
        {
            id: badgeLabel
            anchors.centerIn: parent
            text: String(parent.count)
            font: ThemeManager.captionFont
            color: ThemeManager.primary1
        }
    }

    component CategoryRow: ItemDelegate
    {
        id: categoryRow

        property bool active: false
        property string labelText: ""
        property string iconUrl: ""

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
            color: categoryRow.hovered ? ThemeManager.surface1 : "transparent"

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
                color: categoryRow.active ? ThemeManager.primaryFill : ThemeManager.surface1
                border.width: ThemeManager.borderWidthPx
                border.color: categoryRow.active ? ThemeManager.primary0
                            : categoryRow.hovered ? ThemeManager.primary0
                            : ThemeManager.surface3

                SvgIcon
                {
                    anchors.centerIn: parent
                    size: 11
                    source: categoryRow.active ? "../../rsc/icons/check.svg" : ""
                    color: ThemeManager.primary1
                }
            }

            Item /* Category Icon */
            {
                Layout.alignment: Qt.AlignVCenter
                implicitWidth: 14
                implicitHeight: 14

                SvgIcon
                {
                    anchors.centerIn: parent
                    size: 14
                    source: categoryRow.iconUrl
                    color: categoryRow.active ? ThemeManager.contrast : ThemeManager.contrastDull
                }
            }

            StyledText
            {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                text: categoryRow.labelText
                font: ThemeManager.captionFont
                color: categoryRow.active ? ThemeManager.contrast : ThemeManager.contrastDull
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
            source: "../../rsc/icons/filter.svg"
            color: root.filtering ? ThemeManager.primary1
                 : root.hovered || categoryPopup.opened ? ThemeManager.contrast
                 : ThemeManager.contrastDull
        }

        CountBadge
        {
            Layout.alignment: Qt.AlignVCenter
            count: root.selected.length
        }
    }

    StyledToolTip
    {
        visible: root.hovered && !categoryPopup.opened
        text: root.filtering ? qsTr("Category filter active") : qsTr("Filter by category")
    }

    Popup /* Category Filter Popover */
    {
        id: categoryPopup
        objectName: root.namePrefix + "CategoryPopup"
        x: root.width - width
        y: root.height + 6
        width: 240
        padding: 6
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

        background: ContainerRect
        {
            color: ThemeManager.surface2
            border.color: ThemeManager.surface3
            radius: ThemeManager.outerRadiusPx
        }

        contentItem: Loader
        {
            active: categoryPopup.opened
            sourceComponent: categoryPopupContent
        }
    }

    Component
    {
        id: categoryPopupContent

        ColumnLayout
        {
            spacing: 4
            StyledRowLayout /* Loading & Empty State */
            {
                Layout.alignment: Qt.AlignHCenter
                Layout.margins: 8
                visible: root.categories.length === 0
                spacing: 8
                Item /* Spinner */
                {
                    implicitWidth: 14
                    implicitHeight: 14
                    SvgIcon
                    {
                        anchors.centerIn: parent
                        size: 14
                        source: root.loading ? "../../rsc/icons/refresh.svg" : "../../rsc/icons/tag.svg"
                        color: ThemeManager.contrastDull
                    }
                    RotationAnimation on rotation
                    {
                        running: root.loading && categoryPopup.opened
                        alwaysRunToEnd: true
                        from: 0
                        to: 360
                        duration: 1100
                        loops: Animation.Infinite
                    }
                }
                StyledText
                {
                    text: root.loading ? qsTr("Loading categories…") : qsTr("No categories")
                    font: ThemeManager.captionFont
                    color: ThemeManager.contrastDull
                }
            }
            ScrollView /* Category Rows */
            {
                id: categoryScroll
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(categoryColumn.implicitHeight, 340)
                visible: root.categories.length > 0
                clip: true
                contentWidth: availableWidth
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                ScrollBar.vertical.policy: ScrollBar.AsNeeded
                ColumnLayout
                {
                    id: categoryColumn
                    width: categoryScroll.availableWidth
                    spacing: 2
                    Repeater
                    {
                        model: root.categories
                        delegate: ColumnLayout
                        {
                            id: categoryEntry
                            required property var modelData
                            required property int index
                            readonly property bool firstOfHeader: index === 0
                                || (root.categories[index - 1].header || "") !== (modelData.header || "")
                            Layout.fillWidth: true
                            spacing: 2
                            StyledText /* Group Header */
                            {
                                Layout.fillWidth: true
                                Layout.leftMargin: 8
                                Layout.topMargin: categoryEntry.index === 0 ? 2 : 8
                                text: root._grouped && categoryEntry.firstOfHeader
                                      ? String(categoryEntry.modelData.headerName || "") : ""
                                font: ThemeManager.captionFont
                                color: ThemeManager.contrastDull
                            }
                            CategoryRow
                            {
                                objectName: root.namePrefix + "Category_" + categoryEntry.modelData.name
                                labelText: String(categoryEntry.modelData.displayName || categoryEntry.modelData.name)
                                iconUrl: String(categoryEntry.modelData.iconUrl || "")
                                active: root._isSelected(categoryEntry.modelData.name)
                                onClicked: root.categoryToggled(categoryEntry.modelData.name)
                            }
                        }
                    }
                }
            }
            Separator { visible: root.filtering }
            ItemDelegate /* Clear Selection */
            {
                id: clearRow
                Layout.fillWidth: true
                visible: root.filtering
                implicitHeight: 28
                hoverEnabled: true
                focusPolicy: Qt.NoFocus
                padding: 0
                leftPadding: 8
                rightPadding: 8
                onClicked: root.clearRequested()
                background: Rectangle
                {
                    radius: ThemeManager.innerRadiusPx
                    color: clearRow.hovered ? ThemeManager.surface1 : "transparent"
                    Behavior on color { StyledColorAnimation {} }
                }
                contentItem: RowLayout
                {
                    spacing: 8
                    SvgIcon
                    {
                        Layout.alignment: Qt.AlignVCenter
                        size: 12
                        source: "../../rsc/icons/cross.svg"
                        color: clearRow.hovered ? ThemeManager.contrast : ThemeManager.contrastDull
                    }
                    StyledText
                    {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter
                        text: qsTr("Clear")
                        font: ThemeManager.captionFont
                        color: clearRow.hovered ? ThemeManager.contrast : ThemeManager.contrastDull
                    }
                }
            }
        }
    }
}
