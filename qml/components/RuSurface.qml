import QtQuick
import Amq

// An inked box with a hard sticker shadow: the base of cards, buttons and dialogs.
Item {
  id: surface

  property color fill: Theme.paper
  property color outlineColor: Theme.ink
  property color shadowColor: Theme.ink
  property real outlineWidth: Theme.outline
  property int radius: Theme.radiusSticker
  property int shadowSize: Theme.shadow
  property alias face: face
  default property alias content: face.data

  Rectangle {
    x: surface.shadowSize
    y: surface.shadowSize
    width: parent.width
    height: parent.height
    radius: surface.radius
    color: surface.shadowColor
    visible: surface.shadowSize > 0
  }
  Rectangle {
    id: face
    anchors.fill: parent
    radius: surface.radius
    color: surface.fill
    border.width: surface.outlineWidth
    border.color: surface.outlineColor
  }
}
