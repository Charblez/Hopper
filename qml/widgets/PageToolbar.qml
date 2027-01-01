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
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string resultText: ""
    property real resultMinWidth: 0

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property real _spacing: ThemeManager.contentSpacingPx
    readonly property bool _hasLeading: leadingRow.implicitWidth > 0
    readonly property bool _hasResult: root.resultText.length > 0 || root.resultMinWidth > 0
    readonly property real _targetLeadingWidth: root._hasLeading ? leadingRow.implicitWidth + root._spacing : 0
    readonly property real _targetResultWidth: root._hasResult
                                               ? Math.max(root.resultMinWidth, resultLabel.implicitWidth) + root._spacing
                                               : 0

    property bool _ready: false
    property real _leadingWidth: _targetLeadingWidth
    property real _resultWidth: _targetResultWidth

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
    implicitHeight: ThemeManager.fieldHeightPx
    Component.onCompleted: Qt.callLater(function() { root._ready = true })

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on _leadingWidth
    {
        enabled: root._ready
        StyledNumberAnimation {}
    }

    Behavior on _resultWidth
    {
        enabled: root._ready
        StyledNumberAnimation {}
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledRowLayout /* Leading Controls */
    {
        id: leadingRow
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
    }

    StyledTextField
    {
        id: field
        x: root._leadingWidth
        width: Math.max(0, root.width - root._leadingWidth - root._resultWidth
                        - (actionsRow.implicitWidth > 0 ? actionsRow.implicitWidth + root._spacing : 0))
        anchors.verticalCenter: parent.verticalCenter
        backgroundColor: ThemeManager.surface1
        borderColor: ThemeManager.surface2
        iconSourceEmpty: "../../rsc/icons/search.svg"
        placeholderText: qsTr("Search")
    }

    StyledText /* Result Count */
    {
        id: resultLabel
        anchors.right: actionsRow.implicitWidth > 0 ? actionsRow.left : parent.right
        anchors.rightMargin: actionsRow.implicitWidth > 0 ? root._spacing : 0
        anchors.verticalCenter: parent.verticalCenter
        width: Math.max(root.resultMinWidth, implicitWidth)
        horizontalAlignment: Text.AlignRight
        opacity: root.resultText.length > 0 ? 1.0 : 0.0
        text: root.resultText
        font: ThemeManager.captionFont
        color: ThemeManager.contrastDull

        Behavior on opacity
        {
            enabled: root._ready
            StyledNumberAnimation {}
        }
    }

    StyledRowLayout /* Actions */
    {
        id: actionsRow
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
    }
}
