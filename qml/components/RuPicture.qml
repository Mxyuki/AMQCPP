import QtQuick
import QtQuick.Window
import Amq

// One of AMQ's pictures at a fixed size, with a kit icon in its place until it loads (or if it never does).
Item {
  id: picture

  property url source
  property string fallbackIcon
  property color fallbackColor: Theme.textMain
  property int size: 24

  implicitWidth: size
  implicitHeight: size
  Accessible.ignored: true

  Image {
    id: image
    anchors.fill: parent
    source: picture.source
    sourceSize: Qt.size(picture.width * Screen.devicePixelRatio, picture.height * Screen.devicePixelRatio)
    fillMode: Image.PreserveAspectFit
    asynchronous: true
    smooth: true
    mipmap: true
  }
  RuIcon {
    anchors.centerIn: parent
    visible: image.status !== Image.Ready && picture.fallbackIcon.length > 0
    name: picture.fallbackIcon
    size: picture.size * 0.75
    color: picture.fallbackColor
  }
}
