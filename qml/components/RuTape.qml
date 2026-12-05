import QtQuick
import Amq

// Washi tape on the top edge of a card. Decoration only.
Rectangle {
  property color tint: Theme.tapeStrawberry

  width: 74
  height: 20
  color: tint
  rotation: -5
  z: 2
}
