import QtQuick
import Amq

// The hints a player bought this round, as small icons on their seat.
Row {
  id: marks

  property var hintIds: []
  property int size: 12

  readonly property var icons: ({1: "book", 2: "info", 3: "grid", 4: "tv", 5: "tv", 6: "music"})

  spacing: 2
  visible: hintIds.length > 0
  Accessible.role: Accessible.StaticText
  Accessible.name: qsTr("%n hint(s) used", "", hintIds.length)

  Repeater {
    model: marks.hintIds

    delegate: RuIcon {
      required property int modelData
      name: marks.icons[modelData] || "info"
      size: marks.size
      color: Theme.warning
    }
  }
}
