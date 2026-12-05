import QtQuick
import Amq

// A small round count stuck on the corner of a button.
Rectangle {
  id: ping

  property alias text: label.text
  property color fill: Theme.strawberry

  width: Math.max(height, label.implicitWidth + Theme.space2)
  height: 22
  radius: height / 2
  color: fill
  border.width: Theme.outlineThin
  border.color: Theme.ink
  Accessible.role: Accessible.StaticText

  RuText {
    id: label
    anchors.centerIn: parent
    singleLine: true
    kind: "label"
    font.pixelSize: Theme.sizeXs
    color: Theme.ink
    wrapMode: Text.NoWrap
  }
}
