import QtQuick
import QtQuick.Controls.Basic
import Amq

// A slider in the sticker style: an inked groove with a star handle.
Slider {
  id: slider

  implicitHeight: Theme.hitTarget
  Accessible.name: qsTr("Volume")

  background: Rectangle {
    x: slider.leftPadding
    y: slider.topPadding + slider.availableHeight / 2 - height / 2
    width: slider.availableWidth
    height: 10
    radius: 5
    color: Theme.sunken
    border.width: Theme.outlineThin
    border.color: Theme.ink

    Rectangle {
      width: slider.visualPosition * parent.width
      height: parent.height
      radius: 5
      color: Theme.star
      border.width: Theme.outlineThin
      border.color: Theme.ink
    }
  }

  handle: Rectangle {
    x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
    y: slider.topPadding + slider.availableHeight / 2 - height / 2
    width: 22
    height: 22
    radius: 11
    color: Theme.star
    border.width: Theme.outline
    border.color: Theme.ink

    Rectangle {
      anchors.fill: parent
      anchors.margins: -4
      radius: width / 2
      color: "transparent"
      border.width: 2
      border.color: Theme.focus
      visible: slider.visualFocus
    }
  }
}
