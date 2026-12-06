import QtQuick
import QtQuick.Layouts
import Amq

// One song of the library: the anime, the song and its performer, and the player's record when they heard it.
Item {
  id: row

  required property string anime
  required property string name
  required property string artist
  required property string kindCode
  required property int soloPlays
  required property int soloCorrect
  required property int sharedPlays
  required property int sharedCorrect
  required property var recent

  signal clicked

  implicitHeight: body.implicitHeight + 2 * Theme.space2

  Rectangle {
    anchors.fill: parent
    radius: Theme.radiusSmall
    color: area.containsMouse ? Theme.mauveSoft : "transparent"
  }
  Rectangle {
    anchors.bottom: parent.bottom
    width: parent.width
    height: 1
    color: Theme.line
  }

  RowLayout {
    id: body
    anchors.fill: parent
    anchors.leftMargin: Theme.space2
    anchors.rightMargin: Theme.space2
    spacing: Theme.space3

    ColumnLayout {
      spacing: 0
      Layout.fillWidth: true

      RuText {
        text: row.anime
        kind: "label"
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      RuText {
        text: qsTr("%1 · %2 – %3").arg(row.kindCode).arg(row.name).arg(row.artist)
        kind: "meta"
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
    }
    SongTally {
      visible: row.soloPlays + row.sharedPlays > 0
      soloPlays: row.soloPlays
      soloCorrect: row.soloCorrect
      sharedPlays: row.sharedPlays
      sharedCorrect: row.sharedCorrect
      recent: row.recent
    }
  }
  MouseArea {
    id: area
    anchors.fill: parent
    hoverEnabled: true
    cursorShape: Qt.PointingHandCursor
    onClicked: row.clicked()
  }
}
