import QtQuick
import QtQuick.Layouts
import Amq

// One player in the scores. With showAnswer, their last answer sits under the name, marked right or wrong.
Rectangle {
  id: row

  required property int index
  required property string name
  required property url avatarUrl
  required property int score
  required property bool isSelf
  required property bool resultKnown
  required property bool correct
  required property string lastAnswer
  required property bool lastKnown
  required property bool lastCorrect

  property bool showAnswer: false

  readonly property bool marked: showAnswer ? lastKnown : resultKnown
  readonly property bool wasRight: showAnswer ? lastCorrect : correct

  implicitHeight: Math.max(Theme.hitTarget, content.implicitHeight + Theme.space2)
  radius: Theme.radiusSmall
  color: isSelf ? Theme.blond : "transparent"

  RowLayout {
    id: content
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
    ColumnLayout {
      spacing: 0
      Layout.fillWidth: true

      RuText {
        text: row.name
        kind: "label"
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      RuText {
        visible: row.showAnswer
        text: !row.lastKnown ? qsTr("No answer yet")
                             : row.lastAnswer.length > 0 ? row.lastAnswer : qsTr("No answer")
        kind: "meta"
        color: row.lastKnown ? (row.lastCorrect ? Theme.success : Theme.danger) : Theme.textFaint
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
    }
    RuIcon {
      visible: row.marked
      name: row.wasRight ? "check" : "close"
      size: 14
      color: row.wasRight ? Theme.success : Theme.danger
    }
    RuText {
      text: row.score
      kind: "heading"
      wrapMode: Text.NoWrap
    }
  }
}
