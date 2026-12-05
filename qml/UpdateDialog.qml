import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Offered once at launch when a newer release is out: read what changed, download it, or carry on.
Popup {
  id: dialog

  required property UpdateChecker updates

  modal: true
  focus: true
  anchors.centerIn: Overlay.overlay
  width: Math.min(400, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 400)
  padding: Theme.space5
  closePolicy: Popup.CloseOnEscape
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
        text: qsTr("Update available")
        kind: "title"
        Layout.fillWidth: true
      }
    }
    RuText {
      text: qsTr("%1 → %2").arg(dialog.updates.currentVersion).arg(dialog.updates.latestVersion)
      kind: "mono"
      Layout.fillWidth: true
    }
    RuButton {
      text: qsTr("Patch notes")
      iconName: "external"
      variant: "ghost"
      onClicked: Qt.openUrlExternally(dialog.updates.notesUrl)
    }
    RowLayout {
      spacing: Theme.space2
      Layout.alignment: Qt.AlignRight

      RuButton {
        text: qsTr("Later")
        onClicked: dialog.close()
      }
      RuButton {
        text: qsTr("Update")
        variant: "primary"
        iconName: "download"
        onClicked: {
          Qt.openUrlExternally(dialog.updates.downloadUrl)
          dialog.close()
        }
      }
    }
  }
}
