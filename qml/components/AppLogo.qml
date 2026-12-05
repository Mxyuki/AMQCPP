import QtQuick
import QtQuick.Effects

// The app's own logo, the same picture as the window and launcher icon, with rounded corners.
Item {
  id: logo

  property int size: 22

  implicitWidth: size
  implicitHeight: size

  Image {
    id: picture
    anchors.fill: parent
    source: "qrc:/qt/qml/Amq/assets/app/icon.png"
    sourceSize: Qt.size(logo.size * 2, logo.size * 2)
    fillMode: Image.PreserveAspectCrop
    mipmap: true
    visible: false
  }
  Rectangle {
    id: corners
    anchors.fill: parent
    radius: logo.size / 4
    layer.enabled: true
    visible: false
  }
  MultiEffect {
    anchors.fill: parent
    source: picture
    maskEnabled: true
    maskSource: corners
  }
}
