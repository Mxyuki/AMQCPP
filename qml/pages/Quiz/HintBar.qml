import QtQuick
import QtQuick.Layouts
import Amq

// The hints of a hint room: what the song is still worth, and a button per hint with its price in points.
// A hint that costs as much as the song is still worth, or that was bought, stays greyed out.
Flow {
  id: bar

  required property var quiz

  readonly property var names: ({
    1: qsTr("Name"),
    2: qsTr("Info"),
    3: qsTr("Choices"),
    4: qsTr("Tiny video"),
    5: qsTr("Blur video"),
    6: qsTr("Audio")
  })
  readonly property var icons: ({1: "book", 2: "info", 3: "grid", 4: "tv", 5: "tv", 6: "music"})

  spacing: Theme.space2

  Rectangle {
    implicitWidth: worth.implicitWidth + 2 * Theme.space3
    implicitHeight: Theme.hitTarget
    radius: height / 2
    color: Theme.star
    border.width: Theme.outline
    border.color: Theme.ink
    Accessible.role: Accessible.StaticText
    Accessible.name: worth.text

    RuText {
      id: worth
      anchors.centerIn: parent
      text: qsTr("%n pt(s)", "", bar.quiz.songValue)
      kind: "label"
      font.family: Theme.fontTitle
      font.weight: Font.Normal
      wrapMode: Text.NoWrap
    }
  }

  Repeater {
    model: bar.quiz.hints

    delegate: RuButton {
      required property var modelData
      text: qsTr("%1 · %2").arg(bar.names[modelData.id]).arg(modelData.cost)
      iconName: modelData.used ? "check" : bar.icons[modelData.id]
      variant: modelData.used ? "secondary" : "default"
      enabled: modelData.available
      accessibleName: qsTr("%1 hint, costs %n point(s)", "", modelData.cost).arg(bar.names[modelData.id])
      onClicked: bar.quiz.useHint(modelData.id)
    }
  }
}
