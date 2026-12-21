//---------------------------------------------------------------------------
// Filename: HomePageSortPopup.qml
// Author: Charles Bassani
// Description: Handles sorting and sizing options for the server list
//---------------------------------------------------------------------------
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
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property HomePageSettings _settings: SettingsManager.homePageSettings

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    onClosed: SettingsManager.saveHomePageSettings()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledColumnLayout
    {
        anchors.fill: parent

        /* Card Size */
        SectionHeader { text: "Server Card Size" }

        StyledRowLayout
        {
            Layout.alignment: Qt.AlignHCenter

            ButtonGroup { id: cardSizeButtonGroup }

            SortOptionsRadioButton
            {
                ButtonGroup.group: cardSizeButtonGroup
                text: "Small"
                checked: root._settings.cardSize === HomePageSettings.SMALL
                onClicked: root._settings.cardSize = HomePageSettings.SMALL
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: cardSizeButtonGroup
                text: "Medium"
                checked: root._settings.cardSize === HomePageSettings.MEDIUM
                onClicked: root._settings.cardSize = HomePageSettings.MEDIUM
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: cardSizeButtonGroup
                text: "Large"
                checked: root._settings.cardSize === HomePageSettings.LARGE
                onClicked: root._settings.cardSize = HomePageSettings.LARGE
            }
        }

        /* Sort Mode */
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
                checked: root._settings.sortMode === HomePageSettings.ALPHABETICAL
                onClicked: root._settings.sortMode = HomePageSettings.ALPHABETICAL
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortModeButtonGroup
                text: "Version"
                checked: root._settings.sortMode === HomePageSettings.VERSION
                onClicked: root._settings.sortMode = HomePageSettings.VERSION
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortModeButtonGroup
                text: "Flavor"
                checked: root._settings.sortMode === HomePageSettings.FLAVOR
                onClicked: root._settings.sortMode = HomePageSettings.FLAVOR
            }
        }

        /* Sort Order */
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
                checked: root._settings.sortDirection === HomePageSettings.ASCENDING
                onClicked: root._settings.sortDirection = HomePageSettings.ASCENDING
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortOrderButtonGroup
                text: "Descending"
                checked: root._settings.sortDirection === HomePageSettings.DESCENDING
                onClicked: root._settings.sortDirection = HomePageSettings.DESCENDING
            }
        }
    }
}