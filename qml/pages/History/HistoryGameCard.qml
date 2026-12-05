import QtQuick
import QtQuick.Layouts
import Amq

// One past game: when, where and your score; tap it to list every song with your answer.
RuSurface {
  id: card

  required property var game

  property bool expanded: false

  implicitHeight: body.implicitHeight + 2 * Theme.space4

  ColumnLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space4
    spacing: Theme.space3

    RowLayout {
      spacing: Theme.space3
      Layout.fillWidth: true

      ColumnLayout {
        spacing: 2
        Layout.fillWidth: true

        RuText {
          text: card.game.roomName.length > 0 ? card.game.roomName : qsTr("Game")
          kind: "heading"
          elide: Text.ElideRight
          maximumLineCount: 1
          Layout.fillWidth: true
        }
        RuText {
          text: Qt.formatDateTime(card.game.played, "d MMM yyyy, hh:mm")
          kind: "meta"
          Layout.fillWidth: true
        }
      }
      RuText {
        text: qsTr("%1/%2").arg(card.game.correct).arg(card.game.total)
        kind: "title"
        wrapMode: Text.NoWrap
      }
      RuIcon {
        name: card.expanded ? "chevron-down" : "chevron-right"
        size: 18
      }
    }

    Repeater {
      model: card.expanded ? card.game.songs : []

      delegate: HistorySongRow {
        required property var modelData

        song: modelData
        Layout.fillWidth: true
      }
    }
  }
  MouseArea {
    anchors.fill: parent
    cursorShape: Qt.PointingHandCursor
    onClicked: card.expanded = !card.expanded
  }
}
