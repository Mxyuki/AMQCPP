import QtQuick
import QtQuick.Effects
import Amq

// A kit line icon (assets/icons) tinted with any color.
Item {
  id: icon

  property string name
  property color color: Theme.textMain
  property int size: 16

  implicitWidth: size
  implicitHeight: size

  Image {
    id: glyph
    anchors.fill: parent
    source: icon.name.length > 0 ? Theme.assets + "icons/" + icon.name + ".svg" : ""
    sourceSize: Qt.size(icon.size * 2, icon.size * 2)
    visible: false
  }
  MultiEffect {
    anchors.fill: parent
    source: glyph
    colorization: 1
    colorizationColor: icon.color
  }
}
