//---------------------------------------------------------------------------
// Filename: LoadingPage.qml
// Author: Charles Bassani
// Description: Self-contained startup UI; must not access managers being loaded.
//---------------------------------------------------------------------------
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle
{
    id: root
    property int percentage: 0
    property string statusText: qsTr("Starting Hopper")
    property string errorText: ""
    color: "#111315"

    ColumnLayout
    {
        anchors.centerIn: parent
        width: Math.min(360, parent.width - 64)
        spacing: 20

        Image
        {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 72
            Layout.preferredHeight: 72
            source: "../../rsc/icons/hopper.svg"
            sourceSize.width: 144
            sourceSize.height: 144
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: true
        }

        Text
        {
            Layout.fillWidth: true
            text: qsTr("Hopper")
            color: "#f4f7f8"
            font.family: "Inter"
            font.pixelSize: 24
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
        }

        Text
        {
            Layout.fillWidth: true
            text: root.statusText
            color: "#8b9692"
            font.family: "Inter"
            font.pixelSize: 13
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }

        ProgressBar
        {
            id: progressBar
            objectName: "startupProgress"
            Layout.fillWidth: true
            from: 0
            to: 100
            value: root.percentage
            visible: root.errorText.length === 0
            padding: 0
            Accessible.name: qsTr("Startup progress")

            background: Rectangle
            {
                implicitHeight: 6
                color: "#2e363d"
                radius: 3
            }
            contentItem: Item
            {
                implicitHeight: 6
                Rectangle
                {
                    width: progressBar.visualPosition * parent.width
                    height: parent.height
                    radius: 3
                    color: "#ff7a3d"
                }
            }
        }

        Text
        {
            Layout.fillWidth: true
            visible: root.errorText.length > 0
            text: root.errorText
            color: "#ee6666"
            font.family: "Inter"
            font.pixelSize: 13
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Button
        {
            Layout.alignment: Qt.AlignHCenter
            visible: root.errorText.length > 0
            text: qsTr("Close")
            onClicked: Qt.quit()
        }
    }
}
