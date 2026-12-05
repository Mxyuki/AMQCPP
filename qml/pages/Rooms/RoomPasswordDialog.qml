import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Asks for the password of a private room, whether to join it or to watch it.
Popup {
  id: dialog

  property string roomName
  property string verb: qsTr("Join")

  signal submitted(string password)

  function submit() {
    if (field.text.length === 0) {
      field.error = qsTr("Enter the room password.")
      field.focusInput()
      return
    }
    submitted(field.text)
    close()
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(420, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 420)
  padding: 0
  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
  onOpened: {
    field.text = ""
    field.error = ""
    field.focusInput()
  }

  Overlay.modal: Rectangle { color: Theme.overlay }

  enter: Transition {
    ParallelAnimation {
      NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFast }
      NumberAnimation { property: "scale"; from: 0.9; to: 1; duration: Theme.durationPop; easing.type: Easing.OutBack }
    }
  }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  contentItem: ColumnLayout {
    spacing: Theme.space4

    RuText {
      text: qsTr("%1 is private").arg(dialog.roomName)
      kind: "title"
      Layout.fillWidth: true
      Layout.topMargin: Theme.space5
      Layout.leftMargin: Theme.space5
      Layout.rightMargin: Theme.space5
    }
    RuField {
      id: field
      label: qsTr("Room password")
      echoMode: TextInput.Password
      revealable: true
      required: true
      Layout.fillWidth: true
      Layout.leftMargin: Theme.space5
      Layout.rightMargin: Theme.space5
      onTextChanged: error = ""
      onAccepted: dialog.submit()
    }
    RowLayout {
      spacing: Theme.space2
      Layout.alignment: Qt.AlignRight
      Layout.rightMargin: Theme.space5
      Layout.bottomMargin: Theme.space5

      RuButton {
        text: qsTr("Cancel")
        variant: "ghost"
        onClicked: dialog.close()
      }
      RuButton {
        text: dialog.verb
        variant: "primary"
        onClicked: dialog.submit()
      }
    }
  }
}
