function Component()
{
    if (installer.isInstaller()) {
        component.loaded.connect(this, Component.prototype.loaded);

        installer.setDefaultPageVisible(QInstaller.ComponentSelection, false);
        installer.setDefaultPageVisible(QInstaller.StartMenuSelection, false);
    }
}

Component.prototype.loaded = function()
{
    installer.addWizardPageItem(
        component,
        "ShortcutOptionsForm",
        QInstaller.ReadyForInstallation);

    var options = component.userInterface("ShortcutOptionsForm");
    if (!options)
        return;

    if (systemInfo.kernelType === "linux") {
        options.shortcutLabel.text = "Desktop integration";
        options.startMenuCheckBox.text = "Add Hopper to the Applications menu";
        options.desktopCheckBox.text = "Create a desktop shortcut";
    } else if (systemInfo.kernelType === "darwin") {
        options.shortcutLabel.text = "Application integration";
        options.startMenuCheckBox.text = "Add Hopper.app symlink to Applications folder";
        options.desktopCheckBox.checked = false;
        options.desktopCheckBox.visible = false;
    }
};

Component.prototype.createOperations = function()
{
    component.createOperations();

    if (!installer.isInstaller())
        return;

    var createMenuEntry = true;
    var createDesktop = false;

    var options = component.userInterface("ShortcutOptionsForm");
    if (options) {
        createMenuEntry = options.startMenuCheckBox.checked;
        createDesktop = options.desktopCheckBox.checked;
    }

    if (systemInfo.productType === "windows") {
        if (createMenuEntry) {
            component.addOperation(
                "CreateShortcut",
                "@TargetDir@/appHopper.exe",
                "@StartMenuDir@/Hopper.lnk",
                "workingDirectory=@TargetDir@",
                "iconPath=@TargetDir@/appHopper.exe",
                "description=Hopper Server Manager");
        }

        if (createDesktop) {
            component.addOperation(
                "CreateShortcut",
                "@TargetDir@/appHopper.exe",
                "@DesktopDir@/Hopper.lnk",
                "workingDirectory=@TargetDir@",
                "iconPath=@TargetDir@/appHopper.exe",
                "description=Hopper Server Manager");
        }
    } else if (systemInfo.kernelType === "linux") {
        component.addOperation("Execute", "chmod", "+x", "@TargetDir@/appHopper");

        var desktopContent =
            "Version=1.0\n" +
            "Type=Application\n" +
            "Name=Hopper\n" +
            "GenericName=Minecraft Server Manager\n" +
            "Comment=Lightweight native desktop manager for local Minecraft servers\n" +
            "Exec=\"@TargetDir@/appHopper\"\n" +
            "Path=@TargetDir@\n" +
            "Icon=@TargetDir@/hopper.png\n" +
            "Terminal=false\n" +
            "Categories=Game;Utility;\n" +
            "StartupWMClass=appHopper\n";

        if (createMenuEntry) {
            component.addOperation(
                "CreateDesktopEntry",
                "hopper.desktop",
                desktopContent);
        }

        if (createDesktop) {
            component.addOperation(
                "CreateDesktopEntry",
                "@DesktopDir@/hopper.desktop",
                desktopContent);
            component.addOperation("Execute", "chmod", "+x", "@DesktopDir@/hopper.desktop");
        }
    } else if (systemInfo.kernelType === "darwin") {
        var appBundle = "@TargetDir@/appHopper.app";
        component.addOperation("Execute", "chmod", "+x", appBundle + "/Contents/MacOS/appHopper");

        if (createMenuEntry) {
            var targetDir = installer.value("TargetDir");
            var homeDir = installer.value("HomeDir");

            // Avoid creating a link if the user already installed directly into /Applications
            if (targetDir !== "/Applications" && targetDir !== "/Applications/") {
                var applicationsDir = "/Applications";
                if (homeDir && targetDir.indexOf(homeDir) === 0) {
                    applicationsDir = homeDir + "/Applications";
                    component.addOperation("Mkdir", applicationsDir);
                }

                var linkPath = applicationsDir + "/Hopper.app";
                if (linkPath !== appBundle) {
                    component.addOperation("CreateLink", linkPath, appBundle);
                }
            }
        }
    }
};
