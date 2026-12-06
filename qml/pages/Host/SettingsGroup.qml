import QtQuick
import QtQuick.Layouts
import Amq

// One room setting and its controls in a box of their own, so every button visibly belongs to its setting.
Rectangle {
  id: group

  property string title
  default property alias content: column.data
  property alias spacing: column.spacing

  implicitHeight: column.implicitHeight + 2 * Theme.space3
  radius: Theme.radiusSticker
  color: Theme.sunken
  border.width: Theme.outlineThin
  border.color: Theme.lineStrong

  ColumnLayout {
    id: column
    anchors.fill: parent
    anchors.margins: Theme.space3
    spacing: Theme.space2

    RuText {
      text: group.title
      kind: "field"
      Layout.fillWidth: true
    }
  }
}
