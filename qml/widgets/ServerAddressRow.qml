//---------------------------------------------------------------------------
// Filename: ServerAddressRow.qml
// Author: Charles Bassani
// Description: The address players join with, and a button that copies it
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    spacing: 8

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerShareAddress
    {
        id: shareAddress
        server: root.server
    }

    Rectangle
    {
        implicitWidth: addrBadgeText.implicitWidth + 14
        implicitHeight: 22
        radius: 7
        color: shareAddress.isPublic ? ThemeManager.goodFill : ThemeManager.surface2

        StyledText
        {
            id: addrBadgeText
            anchors.centerIn: parent
            text: shareAddress.isPublic ? qsTr("Public") : qsTr("LAN")
            font: ThemeManager.captionFont
            color: shareAddress.isPublic ? ThemeManager.good : ThemeManager.contrastDull
        }
    }

    StyledText
    {
        text: shareAddress.address.length ? shareAddress.address : qsTr("Address unavailable")
        font: ThemeManager.bodyFont
        color: shareAddress.address.length ? ThemeManager.contrast : ThemeManager.contrastDull
    }

    StyledButton
    {
        implicitWidth: 26
        implicitHeight: 26
        radius: 8
        secondary: true
        enabled: shareAddress.address.length > 0
        iconSize: 14
        iconSource: shareAddress.copied ? "../../rsc/icons/check.svg" : "../../rsc/icons/copy.svg"
        StyledToolTip
        {
            visible: parent.hovered
            text: shareAddress.copied ? qsTr("Copied") : qsTr("Copy address")
        }
        onClicked: shareAddress.copy()
    }
}
