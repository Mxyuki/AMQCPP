import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Saved room settings: save the current form under a name, tap one to load it, or delete it. Settings also travel
// as AMQ's settings codes, copied from here or pasted in, the same codes AMQ's own host window reads and writes.
RuPopup {
  id: popup

  required property HostPresetsController presets

  // What came of the last code copied or pasted.
  property string codeNote

  signal saveRequested(string name)
  signal loadRequested(string name)
  signal codeCopyRequested
  signal codeLoadRequested(string code)

  onOpened: codeNote = ""

  width: Math.min(320, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 320)
  padding: Theme.space3

  background: RuSurface {
    radius: Theme.radiusSticker
  }

  contentItem: RuPopupBody {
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

    RuText {
      text: qsTr("Settings code")
      kind: "field"
      Layout.topMargin: Theme.space2
    }
    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuField {
        id: codeField
        label: qsTr("Settings code")
        labelVisible: false
        placeholderText: qsTr("Paste a code")
        Layout.fillWidth: true
        onAccepted: loadCodeButton.trigger()
        onDisplayTextChanged: popup.codeNote = ""
      }
      RuButton {
        id: loadCodeButton
        text: qsTr("Load")
        enabled: codeField.displayText.trim().length > 0
        onClicked: popup.codeLoadRequested(codeField.displayText.trim())
      }
    }
    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuText {
        text: popup.codeNote
        kind: "meta"
        Layout.fillWidth: true
      }
      RuButton {
        text: qsTr("Copy code")
        iconName: "link"
        variant: "ghost"
        onClicked: popup.codeCopyRequested()
      }
    }
  }
}
