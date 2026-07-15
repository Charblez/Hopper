//---------------------------------------------------------------------------
// Filename: Main.qml
// Author: Charles Bassani
// Description: Main qml form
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
ApplicationWindow
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    width: 640
    height: 480
    visible: true
    title: qsTr("Hello World")

    background: Rectangle
    {
        color: ThemeManager.surface0
    }

    ListView
    {
        id: list
        Component.onCompleted: VersionManifestManager.selectVersionList(FlavorInfo.VANILLA)
        anchors.fill: parent
        model: VersionManifestManager.versionList

        delegate: Text
        {
            width: list.width
            height: releaseType === VersionInfo.RELEASE ? 20 : 0
            required property string version
            required property int releaseType
            visible: releaseType === VersionInfo.RELEASE
            text: version
            color: ThemeManager.primary0
        }
    }
}
