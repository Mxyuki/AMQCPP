import QtQuick
import Amq

// One direct message: ours on the right, theirs on the left, with the time under it.
Item {
  id: message

  required property string text
  required property bool isOwn
  required property string time

  readonly property real maxBubbleWidth: width * 0.8

  implicitHeight: bubble.height + stamp.implicitHeight + 2
  height: implicitHeight

  Rectangle {
    id: bubble
    x: message.isOwn ? message.width - width - Theme.space2 : 0
    width: Math.min(message.maxBubbleWidth, body.implicitWidth + 2 * Theme.space3)
    height: body.implicitHeight + 2 * Theme.space2
    radius: Theme.radiusSticker
    color: message.isOwn ? Theme.sky : Theme.paper
    border.width: Theme.outlineThin
    border.color: Theme.ink

    RuText {
      id: body
      x: Theme.space3
      y: Theme.space2
      width: Math.min(message.maxBubbleWidth - 2 * Theme.space3, implicitWidth)
      text: message.text
      font.pixelSize: Theme.sizeSm
      wrapMode: Text.Wrap
    }
  }
  RuText {
    id: stamp
    anchors.top: bubble.bottom
    anchors.topMargin: 2
    x: message.isOwn ? message.width - width - Theme.space2 : Theme.space1
    text: message.time
    kind: "meta"
    color: Theme.textFaint
  }
}
