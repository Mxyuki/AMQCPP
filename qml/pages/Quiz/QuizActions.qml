import QtQuick
import QtQuick.Layouts
import Amq

// The quiz buttons used every round, right under the answer field so the thumb finds them, and they rise with it
// above the phone keyboard: skip, chat on a phone, resume for everyone in a pause, and the seconds left.
RowLayout {
  id: actions

  required property AmqController amq
  property bool showChatButton: false
  // On a phone the chat keeps only its icon, so the row fits.
  property bool compact: false

  signal chatRequested

  readonly property var quiz: amq.quiz

  spacing: Theme.space2

  RuButton {
    visible: !actions.quiz.isSpectator
    enabled: actions.quiz.canSkip
    text: actions.quiz.skipVoted ? qsTr("Skipping…") : qsTr("Skip")
    variant: actions.quiz.skipVoted ? "secondary" : "default"
    iconName: "chevron-right"
    onClicked: actions.quiz.toggleSkip()
  }
  ChatButton {
    visible: actions.showChatButton
    iconOnly: actions.compact
    accessibleName: qsTr("Chat")
    amq: actions.amq
    onClicked: actions.chatRequested()
  }
  Item {
    Layout.fillWidth: true
  }
  RuButton {
    visible: actions.quiz.canResume
    text: qsTr("Resume")
    variant: "primary"
    iconName: "play"
    onClicked: actions.quiz.resume()
  }
  RuText {
    visible: actions.quiz.phase === "guessing" && actions.quiz.guessSeconds > 0
    text: qsTr("%1 s").arg(Math.ceil(actions.quiz.secondsLeft))
    kind: "heading"
    font.family: Theme.fontFile
    color: actions.quiz.secondsLeft <= 5 ? Theme.danger : Theme.textMain
    wrapMode: Text.NoWrap
    Accessible.name: qsTr("%1 s left").arg(Math.ceil(actions.quiz.secondsLeft))
  }
}
