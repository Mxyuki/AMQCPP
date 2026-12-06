import QtQuick
import QtQuick.Layouts
import Amq

// At the reveal, the player's record on the song that just played; tap it to see the last answers given alone.
ColumnLayout {
  id: record

  required property var values

  property bool expanded: false

  spacing: Theme.space1

  RowLayout {
    spacing: Theme.space2
    Layout.fillWidth: true

    SongTally {
      labelled: true
      soloPlays: record.values.soloPlays
      soloCorrect: record.values.soloCorrect
      sharedPlays: record.values.sharedPlays
      sharedCorrect: record.values.sharedCorrect
      recent: record.values.recent
    }
    RuIcon {
      visible: record.values.answers.length > 0
      name: record.expanded ? "chevron-down" : "chevron-right"
      size: 14
    }
    Item {
      Layout.fillWidth: true
    }

    TapHandler {
      enabled: record.values.answers.length > 0
      onTapped: record.expanded = !record.expanded
    }
  }
  SongAnswers {
    visible: record.expanded
    answers: record.values.answers
    Layout.fillWidth: true
  }
}
