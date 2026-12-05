import QtQuick
import Amq

Text {
  id: text

  property string kind: "body"
  property bool singleLine: false
  readonly property var spec: Theme.textStyles[kind]

  color: spec.color
  // Extra line spacing is added below each line, which pushes a lone line off-center in its box: text that sits alone
  // in a fixed-height box (buttons, chips) says so with singleLine.
  lineHeight: singleLine ? 1 : spec.lineHeight
  wrapMode: Text.Wrap
  font.family: spec.family
  font.pixelSize: spec.size
  font.weight: spec.weight
}
