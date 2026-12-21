//---------------------------------------------------------------------------
// Filename: VersionPicker.qml
// Author: Charles Bassani
// Description: Chooses a Minecraft version, optionally including snapshots
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    //Width of the snapshot toggle, so rows below can line up with the combo
    readonly property real labelWidth: showSnapshotsCB.width + snapshotsText.width + ThemeManager.contentSpacingPx

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias currentIndex: versionCombo.currentIndex
    property alias currentValue: versionCombo.currentValue

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function selectNewest()
    {
        versionCombo.currentIndex = versionCombo.count > 0 ? 0 : -1
        versionCombo._activeValue = versionCombo.currentValue
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledCheckBox /* Snapshots CheckBox */
    {
        id: showSnapshotsCB
    }

    StyledText
    {
        id: snapshotsText
        text: "Snapshots"
    }

    VersionListFilterProxyModel /* Version List Filter Model */
    {
        id: versionListFilterProxyModel
        sourceModel: VersionManifestManager.versionListModel
        showSnapshots: showSnapshotsCB.checked
    }

    StyledCombo /* Version Combo */
    {
        id: versionCombo
        objectName: "newServerVersionCombo"
        Layout.fillWidth: true

        valueRole: "versionInfo"

        selectedDelegate: VersionComboItem
        {
            versionInfo: versionCombo.currentValue
            backgroundColor: "transparent"
        }

        model: versionListFilterProxyModel
        delegate: ItemDelegate
        {
            id: versionComboDelegateRoot
            required property VersionInfo versionInfo
            required property int index

            width: ListView.view.width

            background: null
            padding: 0
            topPadding: 0
            bottomPadding: 0
            leftPadding: 0
            rightPadding: 0

            hoverEnabled: false

            contentItem: VersionComboItem
            {
                versionInfo: versionComboDelegateRoot.versionInfo
                implicitHeight: ThemeManager.fieldHeightPx
                hovered: hoverHandler.hovered
                selected: versionCombo.currentIndex === versionComboDelegateRoot.index
            }

            HoverHandler
            {
                id: hoverHandler
            }
        }

        StyledText /* Empty State */
        {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: versionCombo.leftPadding
            visible: versionCombo.count === 0
            color: ThemeManager.contrastDull
            text: qsTr("No versions yet. Hopper downloads the list when it's online.")
        }
    }
}
