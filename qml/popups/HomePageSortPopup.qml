//---------------------------------------------------------------------------
// Filename: HomePageSortPopup.qml
// Author: Charles Bassani
// Description: Handles sorting and sizing options for the server list
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts
import QtQuick.Dialogs

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledPopup
{
    id: root

    onClosed: AppConfigManager.saveChanges()

    ColumnLayout
    {
        spacing: ThemeManager.contentSpacingPx
        anchors.fill: parent

        SectionHeader
        {
            text: "Server Card Options"
            font.pixelSize: 20
            leftBarOn: false
            rightBarOn: false
        }

        SectionHeader { text: "Server Card Size" }

        RowLayout
        {
            Layout.alignment: Qt.AlignHCenter
            spacing: ThemeManager.contentSpacingPx

            ButtonGroup { id: cardSizeButtonGroup }

            SortOptionsRadioButton
            {
                ButtonGroup.group: cardSizeButtonGroup
                text: "Small"
                checked: AppConfigManager.homePageCardSize === ServerCard.CardSizes.SMALL
                onClicked: AppConfigManager.homePageCardSize = ServerCard.CardSizes.SMALL
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: cardSizeButtonGroup
                text: "Medium"
                checked: AppConfigManager.homePageCardSize === ServerCard.CardSizes.MEDIUM
                onClicked: AppConfigManager.homePageCardSize = ServerCard.CardSizes.MEDIUM
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: cardSizeButtonGroup
                text: "Large"
                checked: AppConfigManager.homePageCardSize === ServerCard.CardSizes.LARGE
                onClicked: AppConfigManager.homePageCardSize = ServerCard.CardSizes.LARGE
            }
        }

        SectionHeader { text: "Sort Mode" }

        RowLayout
        {
            Layout.alignment: Qt.AlignHCenter
            spacing: ThemeManager.contentSpacingPx

            ButtonGroup { id: sortModeButtonGroup }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortModeButtonGroup
                text: "Alphabetical"
                checked: AppConfigManager.homePageSortMode === ServerListFilterProxyModel.ALPHABETICAL
                onClicked: AppConfigManager.homePageSortMode = ServerListFilterProxyModel.ALPHABETICAL
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortModeButtonGroup
                text: "Version"
                checked: AppConfigManager.homePageSortMode === ServerListFilterProxyModel.VERSION
                onClicked: AppConfigManager.homePageSortMode = ServerListFilterProxyModel.VERSION
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortModeButtonGroup
                text: "Flavor"
                checked: AppConfigManager.homePageSortMode === ServerListFilterProxyModel.FLAVOR
                onClicked: AppConfigManager.homePageSortMode = ServerListFilterProxyModel.FLAVOR
            }
        }

        SectionHeader { text: "Sort Order" }

        RowLayout
        {
            Layout.alignment: Qt.AlignHCenter
            spacing: ThemeManager.contentSpacingPx

            ButtonGroup { id: sortOrderButtonGroup }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortOrderButtonGroup
                text: "Ascending"
                checked: AppConfigManager.homePageSortDir === ServerListFilterProxyModel.ASCENDING
                onClicked: AppConfigManager.homePageSortDir = ServerListFilterProxyModel.ASCENDING
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortOrderButtonGroup
                text: "Descending"
                checked: AppConfigManager.homePageSortDir === ServerListFilterProxyModel.DESCENDING
                onClicked: AppConfigManager.homePageSortDir = ServerListFilterProxyModel.DESCENDING
            }
        }
    }
}