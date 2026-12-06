import QtQuick
import QtQuick.Layouts
import Amq

// Multiple choice: the anime to pick from, two per row. The pick is the answer, and can change until time is up.
GridLayout {
  id: grid

  required property var quiz

  columns: 2
  columnSpacing: Theme.space2
  rowSpacing: Theme.space2

  Repeater {
    model: grid.quiz.choices

    delegate: Item {
      id: choice

      required property var modelData
      readonly property string name: modelData.english.length > 0 ? modelData.english : modelData.romaji
      readonly property bool picked: grid.quiz.myAnswer === name
      readonly property bool active: grid.quiz.canAnswer

      implicitHeight: Math.max(Theme.hitTarget + Theme.space2, column.implicitHeight + 2 * Theme.space2)
      Layout.fillWidth: true
      Layout.preferredWidth: 1
      Accessible.role: Accessible.Button
      Accessible.name: name

      RuSurface {
        anchors.fill: parent
        fill: choice.picked ? Theme.star : Theme.paper
        shadowSize: choice.picked || area.pressed ? 0 : Theme.shadowSmall
        radius: Theme.radiusSmall
        opacity: choice.active || choice.picked ? 1 : 0.6

        ColumnLayout {
          id: column
          anchors.left: parent.left
          anchors.right: parent.right
          anchors.verticalCenter: parent.verticalCenter
          anchors.margins: Theme.space3
          spacing: 0

          RuText {
            text: choice.name
            kind: "label"
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
          }
          RuText {
            visible: choice.modelData.romaji.length > 0 && choice.modelData.romaji !== choice.name
            text: choice.modelData.romaji
            kind: "meta"
            elide: Text.ElideRight
            maximumLineCount: 1
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
          }
        }
      }
      MouseArea {
        id: area
        anchors.fill: parent
        enabled: choice.active
        cursorShape: Qt.PointingHandCursor
        onClicked: grid.quiz.submitAnswer(choice.name)
      }
    }
  }
}
