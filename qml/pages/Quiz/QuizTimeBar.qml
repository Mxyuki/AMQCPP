import QtQuick
import Amq

// The guessing time draining away, between the answer field and the buttons under it.
Rectangle {
  id: bar

  required property var quiz

  readonly property bool timing: quiz.phase === "guessing" && quiz.guessSeconds > 0
  readonly property real fraction: timing ? Math.min(1, quiz.secondsLeft / quiz.guessSeconds) : 0

  implicitHeight: 8
  radius: height / 2
  color: Theme.sunken
  border.width: Theme.outlineThin
  border.color: Theme.ink
  opacity: timing ? 1 : 0.4
  Accessible.role: Accessible.ProgressBar
  Accessible.name: qsTr("Time left")

  Rectangle {
    width: Math.max(0, bar.fraction * (parent.width - 2 * Theme.outlineThin))
    height: parent.height - 2 * Theme.outlineThin
    x: Theme.outlineThin
    y: Theme.outlineThin
    radius: height / 2
    color: bar.quiz.secondsLeft <= 5 && bar.timing ? Theme.strawberry : Theme.star
  }
}
