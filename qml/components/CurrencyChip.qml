import QtQuick
import QtQuick.Layouts
import Amq

// One currency the player holds, with AMQ's own picture for it.
Rectangle {
  id: chip

  property url picture
  property string fallbackIcon
  property int amount
  property string accessibleName

  implicitWidth: row.implicitWidth + 2 * Theme.space2
  implicitHeight: 28
  radius: height / 2
  color: Theme.sunken
  border.width: Theme.outlineThin
  border.color: Theme.lineStrong
  Accessible.role: Accessible.StaticText
  Accessible.name: accessibleName + " " + amount

  RowLayout {
    id: row
    anchors.centerIn: parent
    spacing: Theme.space1

    RuPicture {
      source: chip.picture
      fallbackIcon: chip.fallbackIcon
      size: 20
    }
    RuText {
      text: chip.amount.toLocaleString(Qt.locale(), "f", 0)
      kind: "label"
      wrapMode: Text.NoWrap
    }
  }
}
