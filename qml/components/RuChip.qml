import QtQuick
import QtQuick.Layouts
import Amq

// A small label pill for facts about an item: a mode, "Private", a count.
Rectangle {
  id: chip

  property string text
  property string iconName

  implicitWidth: row.implicitWidth + 2 * Theme.space3
  implicitHeight: row.implicitHeight + Theme.space1 + 2
  radius: Theme.radiusPill
  color: Theme.blond
  border.width: Theme.outlineThin
  border.color: Theme.ink

  RowLayout {
    id: row
    anchors.centerIn: parent
    spacing: Theme.space1

    RuIcon {
      visible: chip.iconName.length > 0
      name: chip.iconName
      size: 12
    }
    RuText {
      text: chip.text
      kind: "label"
      font.pixelSize: Theme.sizeXs
      wrapMode: Text.NoWrap
    }
  }
}
