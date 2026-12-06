import QtQuick
import QtQuick.Window
import Amq

// An avatar standing at the bottom of its box, placed as AMQ places it: the picture is drawn wider than the box by
// its size modifier, so characters drawn with more room around them come out as big as the others, about one and a
// half box widths tall. The empty top of the wider pictures is cut off. It breathes a little, and hops when the
// picture changes, unless animations are off.
Item {
  id: figureBox

  property url source
  property int sizeModifier: 0
  property bool animate: DisplaySettings.animateAvatars
  // Breathing out of step with neighbours.
  property int phase: 0
  readonly property bool ready: picture.status === Image.Ready

  // Each pose has its own height; 496 by 350 is the most common.
  readonly property real pictureAspect: ready && picture.implicitWidth > 0
      ? picture.implicitHeight / picture.implicitWidth : 496 / 350
  // A character's height, in widths of the box it is drawn in, whatever its modifier.
  readonly property real characterHeight: 1.55
  readonly property real unit: Math.min(width, height / characterHeight)

  clip: true

  Image {
    id: picture
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: parent.bottom
    width: figureBox.unit * (1 + figureBox.sizeModifier / 100)
    height: width * figureBox.pictureAspect
    source: figureBox.source
    sourceSize.width: width * Screen.devicePixelRatio
    fillMode: Image.PreserveAspectFit
    verticalAlignment: Image.AlignBottom
    asynchronous: true
    smooth: true
    mipmap: true
    transformOrigin: Item.Bottom

    SequentialAnimation on scale {
      running: figureBox.animate && figureBox.visible && figureBox.ready
      loops: Animation.Infinite
      PauseAnimation { duration: figureBox.phase * 230 }
      NumberAnimation { from: 1; to: 1.015; duration: 1600; easing.type: Easing.InOutSine }
      NumberAnimation { from: 1.015; to: 1; duration: 1600; easing.type: Easing.InOutSine }
    }
    onSourceChanged: if (figureBox.animate) hop.restart()

    SequentialAnimation {
      id: hop
      NumberAnimation {
        target: picture; property: "anchors.bottomMargin"; to: 6; duration: 110; easing.type: Easing.OutQuad
      }
      NumberAnimation {
        target: picture; property: "anchors.bottomMargin"; to: 0; duration: 220; easing.type: Easing.OutBounce
      }
    }
  }
}
