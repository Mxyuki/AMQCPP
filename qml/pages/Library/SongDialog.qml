import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// One song in detail: play its mp3 or watch its video, copy its links, open the anime's page, and the
// player's record.
Popup {
  id: dialog

  required property AmqController amq

  readonly property var library: amq.library
  readonly property var song: library.selected
  readonly property var preview: library.preview
  readonly property bool ready: song.annSongId !== undefined
  property string copiedUrl

  function show(annSongId) {
    library.select(annSongId)
    open()
  }

  function toggle(url) {
    if (preview.source.toString() === url)
      preview.togglePause()
    else
      preview.play(url)
  }

  function copy(url) {
    amq.copyText(url)
    copiedUrl = url
    copiedTimer.restart()
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(520, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space4 : 520)
  readonly property real heightLimit: Overlay.overlay
      ? Overlay.overlay.height - Theme.safeTop - Theme.safeBottom - 2 * Theme.space4 : 640

  height: Math.min(content.implicitHeight + 2 * Theme.space5, heightLimit)
  padding: 0
  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
  onAboutToShow: songPlayer.attach()
  onClosed: {
    preview.stop()
    library.select(-1)
  }

  Overlay.modal: Rectangle { color: Theme.overlay }

  enter: Transition {
    ParallelAnimation {
      NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFast }
      NumberAnimation {
        property: "scale"; from: 0.9; to: 1; duration: Theme.durationPop; easing.type: Easing.OutBack
      }
    }
  }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  Binding {
    target: dialog.preview
    property: "volume"
    value: dialog.amq.quiz.playback.volume
  }

  Timer {
    id: copiedTimer
    interval: 1800
    onTriggered: dialog.copiedUrl = ""
  }

  contentItem: RuFlickable {
    contentWidth: width
    contentHeight: content.implicitHeight + 2 * Theme.space5

    ColumnLayout {
      id: content
      x: Theme.space5
      y: Theme.space5
      width: parent.width - 2 * Theme.space5
      spacing: Theme.space4

      ColumnLayout {
        spacing: 2
        Layout.fillWidth: true

        RuText {
          text: dialog.ready ? dialog.song.anime : ""
          kind: "heading"
          Layout.fillWidth: true
        }
        RuText {
          visible: dialog.ready && dialog.song.romaji.length > 0
          text: dialog.ready ? dialog.song.romaji : ""
          kind: "meta"
          Layout.fillWidth: true
        }
        RuText {
          text: dialog.ready ? qsTr("%1 · %2 – %3").arg(dialog.song.kindCode).arg(dialog.song.name)
                                                     .arg(dialog.song.artist) : ""
          kind: "body"
          color: Theme.textSoft
          Layout.fillWidth: true
        }
        RuText {
          readonly property var credits: dialog.ready
              ? [dialog.song.composer.length > 0 ? qsTr("Composer: %1").arg(dialog.song.composer) : "",
                 dialog.song.arranger.length > 0 ? qsTr("Arranger: %1").arg(dialog.song.arranger) : ""]
                  .filter(line => line.length > 0) : []

          visible: credits.length > 0
          text: credits.join(" · ")
          kind: "meta"
          Layout.fillWidth: true
        }
        RuText {
          visible: dialog.ready && dialog.song.facts.length > 0
          text: dialog.ready ? dialog.song.facts : ""
          kind: "meta"
          Layout.fillWidth: true
        }
      }

      SongPlayer {
        id: songPlayer
        preview: dialog.preview
        playback: dialog.amq.quiz.playback
        Layout.fillWidth: true
      }

      ColumnLayout {
        spacing: Theme.space2
        Layout.fillWidth: true

        RuText {
          text: qsTr("Listen")
          kind: "field"
          Layout.fillWidth: true
        }
        RowLayout {
          visible: dialog.ready && dialog.song.links.length === 0
          spacing: Theme.space2

          RuKira {
            visible: dialog.ready && dialog.song.lookingUp
            spinning: visible
            size: 16
          }
          RuText {
            text: dialog.ready && dialog.song.lookingUp ? qsTr("Finding links…") : qsTr("No links.")
            kind: "note"
          }
        }
        Flow {
          spacing: Theme.space2
          Layout.fillWidth: true

          Repeater {
            model: dialog.ready ? dialog.song.links : []

            delegate: RowLayout {
              id: link

              required property var modelData
              readonly property bool current: dialog.preview.source.toString() === modelData.url

              spacing: Theme.space1

              RuButton {
                text: link.modelData.label
                iconName: link.current && dialog.preview.playing ? "pause" : "play"
                variant: link.current ? "secondary" : "default"
                busy: link.current && dialog.preview.loading
                onClicked: dialog.toggle(link.modelData.url)
              }
              RuButton {
                iconOnly: true
                iconName: dialog.copiedUrl === link.modelData.url ? "check" : "link"
                accessibleName: qsTr("Copy %1 link").arg(link.modelData.label)
                variant: "ghost"
                onClicked: dialog.copy(link.modelData.url)
              }
            }
          }
        }
        RuText {
          visible: dialog.preview.failed
          text: qsTr("Can't play this file.")
          kind: "meta"
          color: Theme.danger
          Layout.fillWidth: true
        }
      }

      Flow {
        visible: dialog.ready && dialog.song.animeLinks.length > 0
        spacing: Theme.space2
        Layout.fillWidth: true

        Repeater {
          model: dialog.ready ? dialog.song.animeLinks : []

          delegate: RuButton {
            required property var modelData

            text: modelData.label
            iconName: "external"
            variant: "ghost"
            onClicked: Qt.openUrlExternally(modelData.url)
          }
        }
      }

      ColumnLayout {
        spacing: Theme.space2
        Layout.fillWidth: true

        RuText {
          text: qsTr("Your games")
          kind: "field"
          Layout.fillWidth: true
        }
        RuText {
          visible: dialog.ready && !dialog.song.known
          text: qsTr("Never played.")
          kind: "note"
        }
        SongTally {
          visible: dialog.ready && dialog.song.known
          labelled: true
          soloPlays: dialog.ready ? dialog.song.soloPlays : 0
          soloCorrect: dialog.ready ? dialog.song.soloCorrect : 0
          sharedPlays: dialog.ready ? dialog.song.sharedPlays : 0
          sharedCorrect: dialog.ready ? dialog.song.sharedCorrect : 0
          recent: dialog.ready ? dialog.song.recent : []
        }
        SongAnswers {
          answers: dialog.ready ? dialog.song.answers : []
          Layout.fillWidth: true
        }
      }

      RowLayout {
        spacing: Theme.space2
        Layout.fillWidth: true

        AddToDeckButton {
          amq: dialog.amq
          annSongId: dialog.ready ? dialog.song.annSongId : -1
          enabled: dialog.ready
        }
        Item {
          Layout.fillWidth: true
        }
        RuButton {
          text: qsTr("Close")
          variant: "primary"
          onClicked: dialog.close()
        }
      }
    }
  }
}
