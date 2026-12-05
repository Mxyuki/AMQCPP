import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Everybody's points, best first. A drop-down under the Scores button, so it is one tap from any moment of the round.
RuPopup {
  id: popup

  required property AmqController amq

  width: Math.min(360, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 360)
  height: Math.min(Overlay.overlay ? Overlay.overlay.height * 0.6 : 400, header.implicitHeight + list.contentHeight
                   + 2 * padding + Theme.space2)
  padding: Theme.space3
  margins: Theme.space3

  background: RuSurface {
    radius: Theme.radiusSticker
  }

  contentItem: ColumnLayout {
    spacing: Theme.space2

    RuText {
      id: header
      text: qsTr("Scores")
      kind: "heading"
      Layout.fillWidth: true
    }
    ListView {
      id: list
      clip: true
      model: popup.amq.quiz.scoreboard
      Layout.fillWidth: true
      Layout.fillHeight: true
      ScrollBar.vertical: ScrollBar {}

      delegate: Rectangle {
        id: row

        required property int index
        required property string name
        required property url avatarUrl
        required property int score
        required property bool isSelf
        required property bool resultKnown
        required property bool correct

        width: ListView.view.width
        height: Theme.hitTarget
        radius: Theme.radiusSmall
        color: isSelf ? Theme.blond : "transparent"

        RowLayout {
          anchors.fill: parent
          anchors.leftMargin: Theme.space2
          anchors.rightMargin: Theme.space3
          spacing: Theme.space2

          RuText {
            text: row.index + 1
            kind: "mono"
            horizontalAlignment: Text.AlignRight
            Layout.preferredWidth: 22
          }
          RuAvatar {
            name: row.name
            source: row.avatarUrl
            size: 28
          }
          RuText {
            text: row.name
            kind: "label"
            elide: Text.ElideRight
            maximumLineCount: 1
            Layout.fillWidth: true
          }
          RuIcon {
            visible: row.resultKnown
            name: row.correct ? "check" : "close"
            size: 14
            color: row.correct ? Theme.success : Theme.danger
          }
          RuText {
            text: row.score
            kind: "heading"
            wrapMode: Text.NoWrap
          }
        }
      }
    }
  }
}
