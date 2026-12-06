import QtQuick
import QtQuick.Layouts
import QtMultimedia
import Amq

// The top of the quiz. The song plays in the background; when the answers are revealed the video appears here if the
// player chose 480 or 720, and always the title of the song. Otherwise a short line says what is going on. Beside the
// seats of a big screen, the video stands to the left of the song's box at the height it is given.
GridLayout {
  id: stage

  required property AmqController amq

  readonly property var quiz: amq.quiz
  readonly property var song: quiz.song
  readonly property bool revealed: quiz.phase === "reveal"
  readonly property var kinds: [qsTr("Song"), qsTr("Opening"), qsTr("Ending"), qsTr("Insert song")]
  readonly property string kindText: kindTextOf(song.kind, song.number)

  function kindTextOf(kind, number) {
    const label = kinds[Math.min(kind || 0, kinds.length - 1)]
    return number > 0 && kind >= 1 && kind <= 2 ? qsTr("%1 %2").arg(label).arg(number) : label
  }
  readonly property var hintInfo: quiz.infoHint
  readonly property bool hinted: quiz.nameHint.length > 0 || hintInfo.name !== undefined
  readonly property var seasons: [qsTr("Winter"), qsTr("Spring"), qsTr("Summer"), qsTr("Fall")]
  property bool sideBySide: false
  property real maxVideoHeight: 360
  readonly property real videoHeight: Math.min((sideBySide ? width / 2 : width) * 9 / 16, maxVideoHeight)

  columns: sideBySide ? 2 : 1
  rowSpacing: Theme.space2
  columnSpacing: Theme.space3

  Item {
    visible: stage.quiz.showVideo
    Layout.fillWidth: !stage.sideBySide
    Layout.preferredWidth: stage.sideBySide ? stage.videoHeight * 16 / 9 : -1
    Layout.preferredHeight: stage.videoHeight
    Layout.alignment: Qt.AlignTop

    Rectangle {
      anchors.fill: parent
      radius: Theme.radiusSticker
      color: Theme.ink
      border.width: Theme.outline
      border.color: Theme.ink
    }
    // The tiny video hint shows a small picture; the blur hint draws the video through a very small texture, which
    // smears it without a shader effect (some phones draw those black).
    VideoOutput {
      id: output
      readonly property bool tiny: stage.quiz.videoHint === "tiny"
      readonly property real blurTexture: 24
      anchors.centerIn: parent
      width: (parent.width - 2 * Theme.outline) * (tiny ? 0.2 : 1)
      height: (parent.height - 2 * Theme.outline) * (tiny ? 0.2 : 1)
      fillMode: VideoOutput.PreserveAspectFit
      layer.enabled: stage.quiz.videoHint === "blur"
      layer.smooth: true
      layer.textureSize: Qt.size(blurTexture * 16 / 9, blurTexture)
      Component.onCompleted: stage.quiz.playback.setVideoSink(output.videoSink)
    }
  }

  RuSurface {
    implicitHeight: info.implicitHeight + 2 * Theme.space3
    shadowSize: Theme.shadowSmall
    Layout.fillWidth: true
    Layout.alignment: Qt.AlignTop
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

      ColumnLayout {
        visible: !stage.revealed && stage.hinted
        spacing: 2
        Layout.fillWidth: true

        RuText {
          visible: stage.quiz.nameHint.length > 0
          text: stage.quiz.nameHint
          kind: "heading"
          font.family: Theme.fontFile
          wrapMode: Text.Wrap
          Layout.fillWidth: true
        }
        RuText {
          visible: stage.hintInfo.name !== undefined
          text: stage.hintInfo.name === undefined ? ""
                : qsTr("%1 · %2 · %3").arg(stage.kindTextOf(stage.hintInfo.kind, stage.hintInfo.number))
                                      .arg(stage.hintInfo.name).arg(stage.hintInfo.artist)
          kind: "body"
          font.pixelSize: Theme.sizeSm
          color: Theme.textSoft
          wrapMode: Text.Wrap
          Layout.fillWidth: true
        }
        RuText {
          visible: stage.hintInfo.year > 0
          text: stage.hintInfo.year > 0 ? [stage.hintInfo.season >= 0 ? stage.seasons[stage.hintInfo.season] : "",
                                           stage.hintInfo.year, stage.hintInfo.animeType].join(" ").trim() : ""
          kind: "meta"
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
