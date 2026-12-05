import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Offered once at launch when a newer release is out: the app downloads the installer itself and opens it.
Popup {
  id: dialog

  required property UpdateChecker updates
  readonly property int state: updates.state
  readonly property bool downloading: state === UpdateChecker.Downloading
  readonly property real bytesPerMegabyte: 1024 * 1024

  function megabytes(bytes) {
    return (bytes / bytesPerMegabyte).toFixed(1)
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(400, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 400)
  padding: Theme.space5
  closePolicy: downloading ? Popup.NoAutoClose : Popup.CloseOnEscape
  visible: updates.available
  onClosed: updates.dismiss()

  Overlay.modal: Rectangle { color: Theme.overlay }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  contentItem: ColumnLayout {
    spacing: Theme.space3

    RowLayout {
      spacing: Theme.space3
      Layout.fillWidth: true

      AppLogo {
        size: 36
      }
      RuText {
        text: dialog.state === UpdateChecker.Downloading ? qsTr("Downloading")
            : dialog.state === UpdateChecker.Installing ? qsTr("Installing")
            : dialog.state === UpdateChecker.Failed ? qsTr("Download failed")
            : qsTr("Update available")
        kind: "title"
        Layout.fillWidth: true
      }
    }
    RuText {
      text: qsTr("%1 → %2").arg(dialog.updates.currentVersion).arg(dialog.updates.latestVersion)
      kind: "mono"
      Layout.fillWidth: true
    }
    RuProgress {
      visible: dialog.downloading
      value: dialog.updates.totalBytes > 0 ? dialog.updates.receivedBytes / dialog.updates.totalBytes : 0
      indeterminate: dialog.updates.totalBytes <= 0
      Layout.fillWidth: true
      Layout.topMargin: Theme.space1
    }
    RuText {
      visible: dialog.downloading
      text: dialog.updates.totalBytes > 0
            ? qsTr("%1 / %2 MB").arg(dialog.megabytes(dialog.updates.receivedBytes))
                                .arg(dialog.megabytes(dialog.updates.totalBytes))
            : qsTr("%1 MB").arg(dialog.megabytes(dialog.updates.receivedBytes))
      kind: "mono"
      color: Theme.textSoft
      Layout.alignment: Qt.AlignRight
    }
    RuButton {
      visible: !dialog.downloading
      text: qsTr("Patch notes")
      iconName: "external"
      variant: "ghost"
      onClicked: Qt.openUrlExternally(dialog.updates.notesUrl)
    }
    RowLayout {
      spacing: Theme.space2
      Layout.alignment: Qt.AlignRight

      RuButton {
        text: dialog.downloading ? qsTr("Cancel") : qsTr("Later")
        onClicked: dialog.downloading ? dialog.updates.cancel() : dialog.close()
      }
      RuButton {
        visible: !dialog.downloading
        text: dialog.state === UpdateChecker.Failed ? qsTr("Retry")
            : dialog.state === UpdateChecker.Installing ? qsTr("Install")
            : qsTr("Update")
        variant: "primary"
        iconName: "download"
        onClicked: dialog.updates.install()
      }
    }
  }
}
