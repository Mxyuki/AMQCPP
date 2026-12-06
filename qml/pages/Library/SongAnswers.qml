import QtQuick
import QtQuick.Layouts
import Amq

// The last answers given alone on a song, newest first: right or wrong, what was typed, and when.
ColumnLayout {
  id: list

  property var answers: []

  spacing: Theme.space1

  Repeater {
    model: list.answers

    delegate: RowLayout {
      required property var modelData

      spacing: Theme.space2
      Layout.fillWidth: true

      RuIcon {
        name: modelData.correct ? "check" : "close"
        color: modelData.correct ? Theme.success : Theme.danger
        size: 14
      }
      RuText {
        text: modelData.answer.length > 0 ? modelData.answer : qsTr("No answer")
        kind: "body"
        font.pixelSize: Theme.sizeSm
        color: modelData.answer.length > 0 ? Theme.textMain : Theme.textFaint
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      RuText {
        text: Qt.formatDate(modelData.played, "d MMM yyyy")
        kind: "meta"
        wrapMode: Text.NoWrap
      }
    }
  }
}
