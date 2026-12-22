//---------------------------------------------------------------------------
// Filename: PageToolbar.qml
// Author: Charles Bassani
// Description: The one search row every page uses: optional leading
//              controls, search, a result count and actions
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string resultText: ""

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias text: field.text
    property alias placeholderText: field.placeholderText
    property alias searchEnabled: field.enabled
    property alias searchName: field.objectName
    property alias leading: leadingRow.data
    default property alias actions: actionsRow.data

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function focusSearch()
    {
        field.forceActiveFocus()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    Layout.fillWidth: true

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledRowLayout /* Leading Controls */
    {
        id: leadingRow
        Layout.fillWidth: false    //Only the search field stretches
        visible: children.length > 0
    }

    StyledTextField
    {
        id: field
        Layout.fillWidth: true
        backgroundColor: ThemeManager.surface1
        borderColor: ThemeManager.surface2
        iconSourceEmpty: "../../rsc/icons/search.svg"
        placeholderText: qsTr("Search")
    }

    StyledText /* Result Count */
    {
        text: root.resultText
        font: ThemeManager.captionFont
        color: ThemeManager.contrastDull
    }

    StyledRowLayout /* Actions */
    {
        id: actionsRow
        Layout.fillWidth: false
        visible: children.length > 0
    }
}
