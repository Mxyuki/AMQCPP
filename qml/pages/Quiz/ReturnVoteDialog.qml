import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// The host asks to go back to the lobby: everyone answers yes or no before the time runs out.
Popup {
  id: dialog

  required property AmqController amq

  property int secondsLeft: 0

  readonly property var quiz: amq.quiz

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(400, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 400)
  padding: 0
  closePolicy: Popup.NoAutoClose
  visible: quiz.returnVotePending

  onOpened: secondsLeft = Math.ceil(quiz.returnVoteSeconds)

  Overlay.modal: Rectangle { color: Theme.overlay }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  Timer {
    running: dialog.opened
    repeat: true
    interval: 1000
    onTriggered: dialog.secondsLeft = Math.max(0, dialog.secondsLeft - 1)
  }

  contentItem: ColumnLayout {
    spacing: Theme.space3

    RuText {
      text: qsTr("Back to the lobby?")
      kind: "title"
      Layout.fillWidth: true
      Layout.topMargin: Theme.space5
      Layout.leftMargin: Theme.space5
      Layout.rightMargin: Theme.space5
    }
    RuText {
      text: qsTr("Back to the lobby?")
      kind: "body"
      color: Theme.textSoft
      Layout.fillWidth: true
      Layout.leftMargin: Theme.space5
      Layout.rightMargin: Theme.space5
    }
    RuText {
      text: qsTr("%1 s left to answer").arg(dialog.secondsLeft)
      kind: "mono"
      Layout.leftMargin: Theme.space5
    }
    RowLayout {
      spacing: Theme.space2
      Layout.alignment: Qt.AlignRight
      Layout.rightMargin: Theme.space5
      Layout.bottomMargin: Theme.space5

      RuButton {
        text: qsTr("No, keep playing")
        onClicked: dialog.quiz.voteReturn(false)
      }
      RuButton {
        text: qsTr("Yes, go back")
        variant: "primary"
        onClicked: dialog.quiz.voteReturn(true)
      }
    }
  }
}
