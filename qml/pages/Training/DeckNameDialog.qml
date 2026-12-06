import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Asks for a deck's name, to make a deck or rename one.
Popup {
  id: dialog

  property string title

  signal accepted(string name)

  function show(name) {
    nameField.text = name
    open()
    nameField.focusInput()
  }

  function submit() {
    if (nameField.text.trim().length === 0)
      return
    accepted(nameField.text.trim())
    close()
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(400, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 400)
  padding: Theme.space5
  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

  Overlay.modal: Rectangle { color: Theme.overlay }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  contentItem: ColumnLayout {
    spacing: Theme.space4

    RuText {
      text: dialog.title
      kind: "title"
      Layout.fillWidth: true
    }
    RuField {
      id: nameField
      label: qsTr("Name")
      maximumLength: 40
      placeholderText: qsTr("e.g. 2010s openings")
      Layout.fillWidth: true
      onAccepted: dialog.submit()
    }
    RowLayout {
      spacing: Theme.space2
      Layout.alignment: Qt.AlignRight

      RuButton {
        text: qsTr("Cancel")
        variant: "ghost"
        onClicked: dialog.close()
      }
      RuButton {
        text: qsTr("Save")
        variant: "primary"
        enabled: nameField.text.trim().length > 0
        onClicked: dialog.submit()
      }
    }
  }
}
