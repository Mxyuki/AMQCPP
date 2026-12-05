import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Saved room settings: save the current form under a name, tap one to load it, or delete it.
RuPopup {
  id: popup

  required property HostPresetsController presets

  signal saveRequested(string name)
  signal loadRequested(string name)

  width: Math.min(320, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 320)
  padding: Theme.space3

  background: RuSurface {
    radius: Theme.radiusSticker
  }

  contentItem: ColumnLayout {
    spacing: Theme.space2

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuField {
        id: nameField
        label: qsTr("Name")
        labelVisible: false
        placeholderText: qsTr("Preset name")
        maximumLength: 20
        Layout.fillWidth: true
        onAccepted: saveButton.trigger()
      }
      RuButton {
        id: saveButton
        text: qsTr("Save")
        iconName: "download"
        enabled: nameField.text.trim().length > 0
        onClicked: {
          popup.saveRequested(nameField.text.trim())
          nameField.text = ""
        }
      }
    }
    RuText {
      visible: popup.presets.names.length === 0
      text: qsTr("No presets yet.")
      kind: "meta"
      Layout.fillWidth: true
    }
    Repeater {
      model: popup.presets.names

      delegate: RowLayout {
        id: entry

        required property string modelData

        spacing: Theme.space1
        Layout.fillWidth: true

        RuButton {
          text: entry.modelData
          variant: "ghost"
          iconName: "folder"
          Layout.fillWidth: true
          onClicked: {
            popup.close()
            popup.loadRequested(entry.modelData)
          }
        }
        RuButton {
          iconOnly: true
          iconName: "trash"
          variant: "ghost"
          accessibleName: qsTr("Delete %1").arg(entry.modelData)
          onClicked: popup.presets.remove(entry.modelData)
        }
      }
    }
  }
}
