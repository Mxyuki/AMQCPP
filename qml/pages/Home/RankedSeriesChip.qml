import QtQuick
import QtQuick.Layouts
import Amq

// One region's next start, in the player's own time.
Rectangle {
  id: chip

  property string name
  property string time
  property string day
  property bool highlighted

  implicitWidth: column.implicitWidth + 2 * Theme.space2
  implicitHeight: column.implicitHeight + 2 * Theme.space2
  radius: Theme.radiusSmall
  color: highlighted ? Theme.blond : Theme.sunken
  border.width: Theme.outlineThin
  border.color: highlighted ? Theme.ink : Theme.lineStrong

  ColumnLayout {
    id: column
    anchors.centerIn: parent
    width: parent.width - 2 * Theme.space2
    spacing: 0

    RuText {
      text: chip.name
      kind: "label"
      horizontalAlignment: Text.AlignHCenter
      elide: Text.ElideRight
      maximumLineCount: 1
      Layout.fillWidth: true
    }
    RuText {
      text: chip.time
      kind: "heading"
      font.pixelSize: Theme.sizeMd
      horizontalAlignment: Text.AlignHCenter
      wrapMode: Text.NoWrap
      Layout.fillWidth: true
    }
    RuText {
      text: chip.day
      kind: "meta"
      horizontalAlignment: Text.AlignHCenter
      Layout.fillWidth: true
    }
  }
}
