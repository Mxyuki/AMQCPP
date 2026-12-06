import QtQuick
import QtQuick.Layouts
import Amq

// One day of the schedule. Today stands out; days gone by fade.
Rectangle {
  id: row

  property string weekday
  property string date
  property string type
  property string title
  property string note
  property bool today
  property bool past

  // The pictures AMQ's own schedule uses (quizOfTheDaySchedule.js).
  readonly property var pictures: ({
    ranked: Cdn.badge("dia-2025-s.webp"),
    championship: Cdn.badge("champ1-2025-1.webp"),
    rest: Cdn.emote("shiBlob"),
    themed: Cdn.medal("diamond")
  })

  implicitHeight: content.implicitHeight + 2 * Theme.space2
  radius: Theme.radiusSmall
  color: today ? Theme.blond : Theme.sunken
  border.width: today ? Theme.outline : Theme.outlineThin
  border.color: today ? Theme.ink : Theme.lineStrong
  opacity: past ? 0.6 : 1

  RowLayout {
    id: content
    anchors.fill: parent
    anchors.margins: Theme.space2
    anchors.leftMargin: Theme.space3
    spacing: Theme.space3

    ColumnLayout {
      spacing: 0
      Layout.preferredWidth: 56
      Layout.alignment: Qt.AlignTop

      RuText {
        text: row.weekday
        kind: "label"
      }
      RuText {
        text: row.date
        kind: "meta"
      }
    }
    RuPicture {
      source: row.pictures[row.type] || row.pictures.ranked
      fallbackIcon: "diamond"
      size: 32
      Layout.alignment: Qt.AlignTop
    }
    ColumnLayout {
      spacing: 2
      Layout.fillWidth: true

      RuText {
        text: row.title
        kind: "label"
        wrapMode: Text.Wrap
        Layout.fillWidth: true
      }
      RuText {
        visible: row.note.length > 0
        text: row.note
        kind: "meta"
        wrapMode: Text.Wrap
        Layout.fillWidth: true
      }
    }
  }
}
