import QtQuick
import QtQuick.Layouts
import Amq

// One song of a past game: right or wrong, the anime, the song, and what you answered. Tap it to open the song.
RowLayout {
  id: row

  required property var song

  signal clicked

  readonly property string anime: song.animeEnglish.length > 0 ? song.animeEnglish : song.animeRomaji
  readonly property var kinds: [qsTr("Song"), qsTr("OP"), qsTr("ED"), qsTr("INS")]
  readonly property string kindText: {
    const label = kinds[Math.min(song.kind || 0, kinds.length - 1)]
    return song.number > 0 && song.kind >= 1 && song.kind <= 2 ? label + song.number : label
  }

  spacing: Theme.space3

  RuIcon {
    name: row.song.correct ? "check" : "close"
    color: row.song.correct ? Theme.success : Theme.danger
    size: 16
    Layout.alignment: Qt.AlignTop
    Layout.topMargin: 2
  }
  ColumnLayout {
    spacing: 0
    Layout.fillWidth: true

    RuText {
      text: row.anime
      kind: "label"
      Layout.fillWidth: true
    }
    RuText {
      text: qsTr("%1 · %2 – %3").arg(row.kindText).arg(row.song.name).arg(row.song.artist)
      kind: "meta"
      Layout.fillWidth: true
    }
    RuText {
      visible: !row.song.correct
      text: row.song.answer.length > 0 ? qsTr("You: %1").arg(row.song.answer) : qsTr("No answer")
      kind: "meta"
      color: Theme.danger
      Layout.fillWidth: true
    }
  }

  TapHandler {
    enabled: row.song.annSongId >= 0
    cursorShape: Qt.PointingHandCursor
    onTapped: row.clicked()
  }
}
