//---------------------------------------------------------------------------
// Filename: ModInstaller.qml
// Author: Charles Bassani
// Description: Installs browser projects through a ModManager and knows which
//              ones are already present
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

import "ModProject.js" as ModProject

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
QtObject
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property ModManager manager
    property bool networkOnline: false
    property bool pluginFlavor: false
    property string contentPluralLower: qsTr("mods")

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property InstalledModsModel _installed: manager.installedModel

    //Projects downloaded this session, so buttons reflect intent before the
    //file lands on disk
    property var _requested: ({})

    property Connections _managerConnections: Connections
    {
        target: root.manager
        function onProjectInstallFailed(projectId)
        {
            if(!projectId || root._requested[projectId] !== true) return
            let next = Object.assign({}, root._requested)
            delete next[projectId]
            root._requested = next
        }
        function onInstallFinished()
        {
            root.forgetRequested()
        }
    }

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal modpackConfirmationRequested(var project)

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function forgetRequested()
    {
        root._requested = ({})
    }

    function isInstalled(projectId)
    {
        if(!projectId || projectId.length === 0) return false
        if(root._requested[projectId] === true) return true

        //Reading totalCount re-evaluates bindings whenever the folder is rescanned
        return root._installed.totalCount > 0 && root._installed.isProjectInstalled(projectId)
    }

    function pageUrl(project)
    {
        return ModProject.pageUrl(project, root.pluginFlavor ? "plugin" : "mod")
    }

    function openPage(project)
    {
        ModProject.openUrl(root.pageUrl(project))
    }

    function install(project)
    {
        if(!project || !project.projectId) return
        if(!root.networkOnline)
        {
            NotificationManager.show(qsTr("Internet connection required to download %1.").arg(root.contentPluralLower), "warning")
            return
        }

        if(project.downloadable === false)
        {
            root.openPage(project)
            return
        }

        let next = Object.assign({}, root._requested)
        next[project.projectId] = true
        root._requested = next
        root.manager.installProject(project.projectId,
                                    project.title || "",
                                    project.slug || "",
                                    project.iconUrl || "",
                                    project.description || "",
                                    project.author || "",
                                    project.source || "modrinth",
                                    project.websiteUrl || "")
    }

    function installModpack(project)
    {
        if(!project || !project.projectId) return
        if(!root.networkOnline)
        {
            NotificationManager.show(qsTr("Internet connection required to install modpacks."), "warning")
            return
        }
        if(project.downloadable === false)
        {
            root.openPage(project)
            return
        }

        root.modpackConfirmationRequested(project)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
}
