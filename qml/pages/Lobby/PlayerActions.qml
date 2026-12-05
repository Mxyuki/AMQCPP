import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// What a host can do about another player: look at their profile, hand over the room, or send them away. Kicking asks
// a second time and says what will happen.
Popup {
  id: dialog

  required property AmqController amq

  property string playerName
  property bool confirmingKick: false

  signal profileRequested(string name)

  function show(name) {
    playerName = name
    confirmingKick = false
    open()
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(360, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 360)
  padding: Theme.space5
  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

  Overlay.modal: Rectangle { color: Theme.overlay }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  contentItem: ColumnLayout {
    spacing: Theme.space3

    RuText {
      text: dialog.confirmingKick ? qsTr("Kick %1?").arg(dialog.playerName) : dialog.playerName
      kind: "title"
      font.pixelSize: Theme.sizeLg
      Layout.fillWidth: true
    }
    RuText {
      visible: dialog.confirmingKick
      text: qsTr("Kick %1?").arg(dialog.playerName)
      kind: "body"
      color: Theme.textSoft
      Layout.fillWidth: true
    }

    ColumnLayout {
      visible: !dialog.confirmingKick
      spacing: Theme.space2
      Layout.fillWidth: true

      RuButton {
        text: qsTr("Open profile")
        iconName: "user"
        Layout.fillWidth: true
        onClicked: {
          dialog.close()
          dialog.profileRequested(dialog.playerName)
        }
      }
      RuButton {
        text: qsTr("Make host")
        iconName: "star"
        Layout.fillWidth: true
        onClicked: {
          dialog.amq.lobby.promote(dialog.playerName)
          dialog.close()
        }
      }
      RuButton {
        text: qsTr("Kick from the room")
        variant: "danger"
        iconName: "logout"
        Layout.fillWidth: true
        onClicked: dialog.confirmingKick = true
      }
    }

    RowLayout {
      visible: dialog.confirmingKick
      spacing: Theme.space2
      Layout.alignment: Qt.AlignRight

      RuButton {
        text: qsTr("Keep them")
        onClicked: dialog.close()
      }
      RuButton {
        text: qsTr("Kick %1").arg(dialog.playerName)
        variant: "confirm"
        onClicked: {
          dialog.amq.lobby.kick(dialog.playerName)
          dialog.close()
        }
      }
    }
  }
}
