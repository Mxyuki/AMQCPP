import QtQuick

// The app's own logo, the same picture as the window and launcher icon, with rounded corners baked in.
Item {
  id: logo

  property int size: 22

  implicitWidth: size
  implicitHeight: size

  Image {
    anchors.fill: parent
    source: "qrc:/qt/qml/Amq/assets/app/logo.png"
    sourceSize: Qt.size(logo.size * 2, logo.size * 2)
    fillMode: Image.PreserveAspectFit
    mipmap: true
  }
}
