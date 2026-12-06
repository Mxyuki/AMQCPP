import QtQuick
import QtQuick.Layouts
import QtMultimedia
import Amq

// The top of the quiz. The song plays in the background; when the answers are revealed the video appears here if the
// player chose 480 or 720, and always the title of the song. Otherwise a short line says what is going on.
ColumnLayout {
  id: stage

  required property AmqController amq

  readonly property var quiz: amq.quiz
  readonly property var song: quiz.song
  readonly property bool revealed: quiz.phase === "reveal"
  readonly property var kinds: [qsTr("Song"), qsTr("Opening"), qsTr("Ending"), qsTr("Insert song")]
  readonly property string kindText: {
    const label = kinds[Math.min(song.kind || 0, kinds.length - 1)]
    return song.number > 0 && song.kind >= 1 && song.kind <= 2 ? qsTr("%1 %2").arg(label).arg(song.number) : label
  }
  readonly property real videoHeight: Math.min(width * 9 / 16, maxVideoHeight)
  property real maxVideoHeight: 360

  spacing: Theme.space2

  Item {
    visible: stage.quiz.showVideo
    Layout.fillWidth: true
    Layout.preferredHeight: stage.videoHeight

    Rectangle {
      anchors.fill: parent
      radius: Theme.radiusSticker
      color: Theme.ink
      border.width: Theme.outline
      border.color: Theme.ink
    }
    VideoOutput {
      id: output
      anchors.fill: parent
      anchors.margins: Theme.outline
      fillMode: VideoOutput.PreserveAspectFit
      Component.onCompleted: stage.quiz.playback.setVideoSink(output.videoSink)
    }
  }

  RuSurface {
    implicitHeight: info.implicitHeight + 2 * Theme.space3
    shadowSize: Theme.shadowSmall
    Layout.fillWidth: true
    Layout.rightMargin: Theme.shadowSmall

    ColumnLayout {
      id: info
      anchors.fill: parent
      anchors.margins: Theme.space3
      spacing: 2

      RowLayout {
        visible: !stage.revealed
        spacing: Theme.space2
        Layout.fillWidth: true

        RuKira {
          visible: stage.quiz.phase === "loading"
          spinning: visible
          size: 18
        }
        RuText {
          text: {
            switch (stage.quiz.phase) {
            case "guessing": return stage.quiz.canAnswer ? qsTr("Which anime?")
                                                         : qsTr("Guessing…")
            case "answers": return qsTr("Time's up.")
            case "over": return qsTr("The quiz is over.")
            default: return qsTr("Loading…")
            }
          }
          kind: "note"
          Layout.fillWidth: true
        }
      }

      RowLayout {
        visible: stage.quiz.paused || stage.quiz.resuming
        spacing: Theme.space2
        Layout.fillWidth: true

        RuIcon {
          name: stage.quiz.resuming ? "play" : "pause"
          size: 16
          color: Theme.warning
        }
        RuText {
          text: stage.quiz.resuming ? qsTr("Resuming…")
                                    : qsTr("Pausing after this song.")
          kind: "label"
          color: Theme.warning
          Layout.fillWidth: true
        }
      }

      ColumnLayout {
        visible: stage.revealed
        spacing: 2
        Layout.fillWidth: true

        RuText {
          text: stage.song.animeEnglish || stage.song.animeRomaji
          kind: "heading"
          Layout.fillWidth: true
        }
        RuText {
          visible: stage.song.animeRomaji.length > 0 && stage.song.animeRomaji !== stage.song.animeEnglish
          text: stage.song.animeRomaji
          kind: "meta"
          Layout.fillWidth: true
        }
        RuText {
          text: qsTr("%1 · %2 · %3").arg(stage.kindText).arg(stage.song.name).arg(stage.song.artist)
          kind: "body"
          font.pixelSize: Theme.sizeSm
          color: Theme.textSoft
          Layout.fillWidth: true
        }
        RevealRecord {
          visible: stage.amq.library.revealed.known === true
                   && stage.amq.library.revealed.annSongId === stage.song.annSongId
          values: stage.amq.library.revealed
          Layout.fillWidth: true
          Layout.topMargin: Theme.space1
        }
      }
    }
  }
}
