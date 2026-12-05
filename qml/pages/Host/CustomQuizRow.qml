import QtQuick
import QtQuick.Layouts
import Amq

// One custom quiz in the browser: its name, who made it, and what it plays. Tap it to host it.
Rectangle {
  id: row

  required property int quizId
  required property string name
  required property string creator
  required property int songCount
  required property int likes
  required property string difficulty
  required property bool openings
  required property bool endings
  required property bool inserts

  signal picked

  readonly property var difficultyNames: ({
    easy: qsTr("Easy"),
    medium: qsTr("Medium"),
    hard: qsTr("Hard")
  })
  readonly property string kinds: [openings ? qsTr("OP") : "", endings ? qsTr("ED") : "", inserts ? qsTr("INS") : ""]
      .filter(kind => kind.length > 0).join(" · ")

  implicitHeight: body.implicitHeight + 2 * Theme.space2
  radius: Theme.radiusSmall
  color: area.containsMouse ? Theme.blond : "transparent"
  activeFocusOnTab: true
  Accessible.role: Accessible.Button
  Accessible.name: qsTr("%1 by %2").arg(name).arg(creator)
  Accessible.onPressAction: picked()
  Keys.onReturnPressed: picked()
  Keys.onSpacePressed: picked()

  ColumnLayout {
    id: body
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.verticalCenter: parent.verticalCenter
    anchors.leftMargin: Theme.space2
    anchors.rightMargin: Theme.space2
    spacing: Theme.space1

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuText {
        text: row.name
        kind: "label"
        font.pixelSize: Theme.sizeMd
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      RuIcon {
        name: "heart"
        size: 12
        color: Theme.textSoft
      }
      RuText {
        text: row.likes
        kind: "meta"
        wrapMode: Text.NoWrap
      }
    }
    RuText {
      text: qsTr("By %1").arg(row.creator)
      kind: "meta"
      elide: Text.ElideRight
      maximumLineCount: 1
      Layout.fillWidth: true
    }
    Flow {
      spacing: Theme.space1
      Layout.fillWidth: true

      RuChip {
        text: qsTr("%n song(s)", "", row.songCount)
      }
      RuChip {
        visible: row.kinds.length > 0
        text: row.kinds
      }
      RuChip {
        text: row.difficultyNames[row.difficulty] || ""
      }
    }
  }
  Rectangle {
    anchors.fill: parent
    radius: parent.radius
    color: "transparent"
    border.width: 2
    border.color: Theme.focus
    visible: row.activeFocus
  }
  Rectangle {
    anchors.bottom: parent.bottom
    anchors.left: parent.left
    anchors.right: parent.right
    height: 1
    color: Theme.line
  }
  MouseArea {
    id: area
    anchors.fill: parent
    hoverEnabled: true
    cursorShape: Qt.PointingHandCursor
    onClicked: row.picked()
  }
}
