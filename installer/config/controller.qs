// An update installs over the previous version: the old one is removed first, settings and saved accounts stay.
function Controller() {
}

Controller.prototype.TargetDirectoryPageCallback = function() {
    var page = gui.currentPageWidget();
    page.TargetDirectoryLineEdit.textChanged.connect(this, Controller.prototype.removePrevious);
    Controller.prototype.removePrevious(page.TargetDirectoryLineEdit.text);
};

Controller.prototype.removePrevious = function(directory) {
    var uninstaller = directory + "/uninstall.exe";
    if (installer.fileExists(uninstaller))
        installer.execute(uninstaller, ["purge", "--confirm-command"]);
};
