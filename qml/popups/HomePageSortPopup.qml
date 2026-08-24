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

        SectionHeader
        {
            text: "Server Card Options"
            font.pixelSize: 20
            leftBarOn: false
            rightBarOn: false
        }

        SectionHeader { text: "Server Card Size" }

        //-------------------------------------------------------------------
        // Card Size Options
        //-------------------------------------------------------------------
        StyledRowLayout
        {
            Layout.alignment: Qt.AlignHCenter

            ButtonGroup { id: cardSizeButtonGroup }

            SortOptionsRadioButton
            {
                ButtonGroup.group: cardSizeButtonGroup
                text: "Small"
                checked: _settings.cardSize === HomePageSettings.SMALL
                onClicked: _settings.cardSize = HomePageSettings.SMALL
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: cardSizeButtonGroup
                text: "Medium"
                checked: _settings.cardSize === HomePageSettings.MEDIUM
                onClicked: _settings.cardSize = HomePageSettings.MEDIUM
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: cardSizeButtonGroup
                text: "Large"
                checked: _settings.cardSize === HomePageSettings.LARGE
                onClicked: _settings.cardSize = HomePageSettings.LARGE
            }
        }

        //-------------------------------------------------------------------
        // Sort Mode Options
        //-------------------------------------------------------------------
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
                checked: _settings.sortMode === HomePageSettings.ALPHABETICAL
                onClicked: _settings.sortMode = HomePageSettings.ALPHABETICAL
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortModeButtonGroup
                text: "Version"
                checked: _settings.sortMode === HomePageSettings.VERSION
                onClicked: _settings.sortMode = HomePageSettings.VERSION
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortModeButtonGroup
                text: "Flavor"
                checked: _settings.sortMode === HomePageSettings.FLAVOR
                onClicked: _settings.sortMode = HomePageSettings.FLAVOR
            }
        }

        //-------------------------------------------------------------------
        // Sort Order Options
        //-------------------------------------------------------------------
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
                checked: _settings.sortDirection === HomePageSettings.ASCENDING
                onClicked: _settings.sortDirection = HomePageSettings.ASCENDING
            }

            SortOptionsRadioButton
            {
                ButtonGroup.group: sortOrderButtonGroup
                text: "Descending"
                checked: _settings.sortDirection === HomePageSettings.DESCENDING
                onClicked: _settings.sortDirection = HomePageSettings.DESCENDING
            }
        }
    }

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property HomePageSettings _settings: SettingsManager.homePageSettings
}