import QtQuick
import Amq

// The four-pointed star. It spins while something is loading.
Item {
  id: kira

  property int size: 16
  property bool spinning: false

  implicitWidth: size
  implicitHeight: size

  Image {
    anchors.fill: parent
    source: Theme.assets + "kira.svg"
    sourceSize: Qt.size(kira.size * 2, kira.size * 2)

    RotationAnimation on rotation {
      running: kira.spinning
      from: 0
      to: 360
      duration: 1400
      loops: Animation.Infinite
    }
  }
}
