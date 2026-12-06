import QtQuick
import QtQuick.Layouts
import Amq

// The player's record on a song: games alone first, games with others smaller and fainter, then the last answers
// given alone as dots, newest on the left. labelled spells out what the numbers are, where there is room.
RowLayout {
  id: tally

  property int soloPlays: 0
  property int soloCorrect: 0
  property int sharedPlays: 0
  property int sharedCorrect: 0
  property var recent: []
  property bool labelled: false

  readonly property int dotSize: labelled ? 10 : 8

  spacing: Theme.space2

  RuText {
    visible: tally.soloPlays > 0 || tally.labelled
    text: tally.labelled ? qsTr("Solo %1/%2").arg(tally.soloCorrect).arg(tally.soloPlays)
                         : qsTr("%1/%2").arg(tally.soloCorrect).arg(tally.soloPlays)
    kind: "label"
    wrapMode: Text.NoWrap
  }
  RuText {
    visible: tally.sharedPlays > 0
    text: tally.labelled ? qsTr("With others %1/%2").arg(tally.sharedCorrect).arg(tally.sharedPlays)
                         : qsTr("+%1/%2").arg(tally.sharedCorrect).arg(tally.sharedPlays)
    kind: "meta"
    wrapMode: Text.NoWrap
  }
  Row {
    visible: tally.recent.length > 0
    spacing: 3
    Layout.alignment: Qt.AlignVCenter

    Repeater {
      model: tally.recent

      delegate: Rectangle {
        required property bool modelData

        width: tally.dotSize
        height: tally.dotSize
        radius: width / 2
        color: modelData ? Theme.success : Theme.danger
        border.width: 1
        border.color: Theme.ink
      }
    }
  }
}
