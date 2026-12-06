import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Everybody's points, best first. A drop-down under the Scores button, so it is one tap from any moment of the round.
// When friends play too, a second tab lists only them, with their last answer and whether it was right.
RuPopup {
  id: popup

  required property AmqController amq

  readonly property var quiz: amq.quiz
  readonly property bool friendsPlaying: quiz.friendBoard.count > 0
  readonly property bool friendsShown: friendsPlaying && tabs.currentIndex === 1

  width: Math.min(360, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 360)
  height: Math.min(Overlay.overlay ? Overlay.overlay.height * 0.6 : 400, header.implicitHeight + list.contentHeight
                   + 2 * padding + Theme.space2)
  padding: Theme.space3

  background: RuSurface {
    radius: Theme.radiusSticker
  }

  contentItem: ColumnLayout {
    spacing: Theme.space2

    RowLayout {
      id: header
      spacing: Theme.space2
      Layout.fillWidth: true

      RuText {
        text: qsTr("Scores")
        kind: "heading"
        Layout.fillWidth: true
      }
      RuTabs {
        id: tabs
        visible: popup.friendsPlaying
        model: [qsTr("All"), qsTr("Friends")]
      }
    }
    ListView {
      id: list
      clip: true
      model: popup.friendsShown ? popup.quiz.friendBoard : popup.quiz.scoreboard
      Layout.fillWidth: true
      Layout.fillHeight: true
      ScrollBar.vertical: ScrollBar {}

      delegate: ScoreRow {
        width: ListView.view.width
        showAnswer: popup.friendsShown
      }
    }
  }
}
