// Start menu and desktop shortcuts.
function Component() {
}

Component.prototype.createOperations = function() {
    component.createOperations();
    if (systemInfo.productType !== "windows")
        return;
    component.addOperation("CreateShortcut", "@TargetDir@/amqclient.exe", "@StartMenuDir@/AMQ Client.lnk",
                           "workingDirectory=@TargetDir@", "iconPath=@TargetDir@/amqclient.exe");
    component.addOperation("CreateShortcut", "@TargetDir@/amqclient.exe", "@DesktopDir@/AMQ Client.lnk",
                           "workingDirectory=@TargetDir@", "iconPath=@TargetDir@/amqclient.exe");
};
