//---------------------------------------------------------------------------
// Filename: ModCategoryChips.qml
// Author: Charles Bassani
// Description: Selected category filters; clicking one removes it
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
Flow
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property ModBrowserModel browser

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    visible: root.browser.selectedCategories.length > 0
    spacing: 6

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Repeater
    {
        model: root.browser.selectedCategories

        delegate: Button
        {
            id: categoryChip
            required property string modelData

            implicitHeight: 24
            leftPadding: 10
            rightPadding: 8
            topPadding: 0
            bottomPadding: 0
            hoverEnabled: true
            focusPolicy: Qt.NoFocus
            onClicked: root.browser.toggleCategory(categoryChip.modelData)

            background: Rectangle
            {
                radius: height / 2
                color: ThemeManager.primaryFill
                border.width: ThemeManager.borderWidthPx
                border.color: categoryChip.hovered ? ThemeManager.primary1 : ThemeManager.primary0

                Behavior on border.color { StyledColorAnimation {} }
            }

            contentItem: RowLayout
            {
                spacing: 6

                StyledText
                {
                    Layout.alignment: Qt.AlignVCenter
                    text: root.browser.categoryDisplayName(categoryChip.modelData)
                    font: ThemeManager.captionFont
                }

                SvgIcon
                {
                    Layout.alignment: Qt.AlignVCenter
                    size: 10
                    source: "../../rsc/icons/cross.svg"
                    color: categoryChip.hovered ? ThemeManager.contrast : ThemeManager.contrastDull
                }
            }

            StyledToolTip
            {
                visible: categoryChip.hovered
                text: qsTr("Remove filter")
            }
        }
    }
}
