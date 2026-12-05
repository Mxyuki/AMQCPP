import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Sound and picture: audio only, or video at 480 or 720 (shown when the answers come in), and the volume.
RuPopup {
  id: popup

  required property AmqController amq

  readonly property var qualities: [0, 480, 720]
  readonly property var playback: amq.quiz.playback

  signal leaveRequested

  width: Math.min(340, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 340)
  padding: Theme.space4
  margins: Theme.space3

  background: RuSurface {
    radius: Theme.radiusSticker
  }

  contentItem: ColumnLayout {
    spacing: Theme.space3

    RuText {
      text: qsTr("Sound and picture")
      kind: "heading"
      Layout.fillWidth: true
    }
    ColumnLayout {
      spacing: Theme.space1
      Layout.fillWidth: true

      RuText {
        text: qsTr("Quality")
        kind: "field"
      }
      RuTabs {
        model: [qsTr("Audio only"), qsTr("480p"), qsTr("720p")]
        currentIndex: Math.max(0, popup.qualities.indexOf(popup.playback.quality))
        onCurrentIndexChanged: popup.playback.quality = popup.qualities[currentIndex]
        Layout.fillWidth: true
      }
      RuText {
        text: popup.playback.quality === 0 ? qsTr("No video.")
                                           : qsTr("Video at the reveal.")
        kind: "meta"
        Layout.fillWidth: true
      }
    }
    ColumnLayout {
      spacing: 0
      Layout.fillWidth: true

      RuText {
        text: qsTr("Volume")
        kind: "field"
      }
      RuSlider {
        from: 0
        to: 1
        value: popup.playback.volume
        onMoved: popup.playback.volume = value
        Layout.fillWidth: true
      }
    }
    RuButton {
      text: qsTr("Leave the room")
      iconName: "logout"
      Layout.alignment: Qt.AlignRight
      onClicked: {
        popup.close()
        popup.leaveRequested()
      }
    }
  }
}
