//---------------------------------------------------------------------------
// Filename: FeedbackBanner.qml
// Author: Charles Bassani
// Description: Inline message with an optional action, hidden when empty
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Rectangle
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string text
    property string kind: "info"    //"good", "bad", "warning" or "info"

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property color _accent: kind === "good" ? ThemeManager.good
                                     : kind === "bad" ? ThemeManager.bad
                                     : kind === "warning" ? ThemeManager.warning
                                     : ThemeManager.contrastDull

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    default property alias actions: actionsRow.data

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    visible: text.length > 0
    Layout.fillWidth: true
    implicitHeight: Math.max(label.implicitHeight, actionsRow.implicitHeight) + ThemeManager.contentSpacingPx * 1.5
    radius: ThemeManager.innerRadiusPx
    border.width: ThemeManager.borderWidthPx
    border.color: kind === "info" ? ThemeManager.surface3 : _accent
    color: kind === "good" ? ThemeManager.goodFill
           : kind === "bad" ? ThemeManager.badFill
           : kind === "warning" ? ThemeManager.warningFill
           : ThemeManager.surface2

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledRowLayout
    {
        anchors.fill: parent
        anchors.leftMargin: ThemeManager.contentSpacingPx
        anchors.rightMargin: ThemeManager.contentSpacingPx * 0.75

        StyledText /* Message */
        {
            id: label
            Layout.fillWidth: true
            text: root.text
            color: root._accent
            wrapMode: Text.WordWrap
        }

        StyledRowLayout /* Actions */
        {
            id: actionsRow
        }
    }
}
