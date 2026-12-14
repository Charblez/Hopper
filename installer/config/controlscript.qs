function Controller()
{
}

Controller.prototype.ReadyForInstallationPageCallback = function()
{
    if (!installer.isInstaller())
        return;

    var page = gui.pageById(QInstaller.ReadyForInstallation);
    if (!page)
        return;

    var summary = gui.findChild(page, "ComponentSummaryScrollArea");
    if (summary)
        summary.visible = false;
};
