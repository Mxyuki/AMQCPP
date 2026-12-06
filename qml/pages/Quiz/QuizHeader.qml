import QtQuick
import QtQuick.Layouts
import Amq

// Where we are in the quiz: song count, the phase, and the buttons for scores and sound, and the host's pause
// and return to the lobby, up here, away from the thumb. One line, so the phone keeps its height for the answers.
ColumnLayout {
  id: header

  required property AmqController amq
  // On a phone the buttons keep only their icon.
  property bool compact: false

  signal leaveRequested

  readonly property var quiz: amq.quiz

  spacing: Theme.space2
  // The popups sit on the overlay: they would stay over the next page.
  onVisibleChanged: if (!visible) {
    scores.close()
    playback.close()
  }

  RowLayout {
    spacing: Theme.space2
    Layout.fillWidth: true

    ColumnLayout {
      spacing: 0
      Layout.fillWidth: true

      RuText {
        text: header.quiz.songTotal > 0 ? qsTr("Song %1/%2").arg(header.quiz.songNumber).arg(header.quiz.songTotal)
                                        : qsTr("Getting ready")
        kind: "label"
        font.pixelSize: Theme.sizeMd
        wrapMode: Text.NoWrap
        elide: Text.ElideRight
        Layout.fillWidth: true
      }
      RuText {
        text: header.phaseText()
        kind: "meta"
        wrapMode: Text.NoWrap
        elide: Text.ElideRight
        Layout.fillWidth: true
      }
    }
    RuButton {
      visible: header.quiz.canPause
      iconOnly: true
      iconName: "pause"
      accessibleName: qsTr("Pause after this song")
      onClicked: header.quiz.pause()
    }
    RuButton {
      visible: header.quiz.canAskToReturn
      iconOnly: true
      iconName: "refresh"
      accessibleName: qsTr("Back to lobby")
      onClicked: returnConfirm.open()

      RuConfirm {
        id: returnConfirm
        text: qsTr("Vote back to lobby?")
        confirmText: qsTr("Vote")
        y: parent.height + Theme.space2
        x: Math.min(0, parent.width - width)
        onConfirmed: header.quiz.askToReturn()
      }
    }
    RuButton {
      text: qsTr("Scores")
      iconOnly: header.compact
      accessibleName: text
      iconName: "star"
      onClicked: scores.toggle()

      ScoreboardPopup {
        id: scores
        amq: header.amq
        y: parent.height + Theme.space2
        x: Math.min(0, parent.width - width)
      }
    }
    RuButton {
      iconOnly: true
      iconName: "settings"
      accessibleName: qsTr("Sound, picture and leaving")
      onClicked: playback.toggle()

      PlaybackPopup {
        id: playback
        amq: header.amq
        y: parent.height + Theme.space2
        x: parent.width - width
        onLeaveRequested: header.leaveRequested()
      }
    }
  }

  function phaseText() {
    switch (quiz.phase) {
    case "guessing": return qsTr("Guess now")
    case "answers": return qsTr("Time's up")
    case "reveal": return qsTr("The answer")
    case "over": return qsTr("Finished")
    default: return qsTr("Loading the song")
    }
  }
}
