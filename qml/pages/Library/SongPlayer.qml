import QtQuick
import QtQuick.Layouts
import QtMultimedia
import Amq

// The song being previewed: its video when it has one, play and pause, the time to drag, and the volume.
ColumnLayout {
  id: player

  required property var preview
  required property var playback

  // The window showing the player takes the picture when it opens: several windows share one preview.
  function attach() {
    preview.setVideoSink(output.videoSink)
  }

  function clock(milliseconds) {
    const seconds = Math.max(0, Math.floor(milliseconds / 1000))
    return "%1:%2".arg(Math.floor(seconds / 60)).arg(String(seconds % 60).padStart(2, "0"))
  }

  visible: preview.source.toString().length > 0
  spacing: Theme.space2

  Item {
    visible: player.preview.hasVideo
    Layout.fillWidth: true
    Layout.preferredHeight: width * 9 / 16

    Rectangle {
      anchors.fill: parent
      radius: Theme.radiusSticker
      color: Theme.ink
    }
    VideoOutput {
      id: output
      anchors.fill: parent
      anchors.margins: Theme.outline
      fillMode: VideoOutput.PreserveAspectFit
    }
    TapHandler {
      onTapped: player.preview.togglePause()
    }
  }

  RowLayout {
    spacing: Theme.space2
    Layout.fillWidth: true

    RuButton {
      iconOnly: true
      iconName: player.preview.playing ? "pause" : "play"
      accessibleName: player.preview.playing ? qsTr("Pause") : qsTr("Play")
      busy: player.preview.loading
      onClicked: player.preview.togglePause()
    }
    RuText {
      text: player.clock(timeline.pressed ? timeline.value : player.preview.position)
      kind: "mono"
      font.pixelSize: Theme.sizeSm
      wrapMode: Text.NoWrap
    }
    RuSlider {
      id: timeline
      from: 0
      to: Math.max(1, player.preview.duration)
      enabled: player.preview.duration > 0
      Accessible.name: qsTr("Position")
      Layout.fillWidth: true
      onMoved: player.preview.seek(value)

      Binding on value {
        when: !timeline.pressed
        value: player.preview.position
      }
    }
    RuText {
      text: player.clock(player.preview.duration)
      kind: "mono"
      font.pixelSize: Theme.sizeSm
      wrapMode: Text.NoWrap
    }
  }

  RowLayout {
    spacing: Theme.space2
    Layout.fillWidth: true

    RuIcon {
      name: "music"
      size: 16
      color: Theme.textSoft
    }
    RuSlider {
      from: 0
      to: 1
      value: player.playback.volume
      Layout.fillWidth: true
      onMoved: player.playback.volume = value
    }
  }
}
