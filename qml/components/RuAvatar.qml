import QtQuick
import QtQuick.Shapes
import Amq

// A round badge for a person. With a source it shows their AMQ avatar; until it arrives (or without one) it shows
// the first letter of the name, colored from the name so it stays the same.
Rectangle {
  id: avatar

  property string name
  property url source
  property int size: 44
  readonly property var palette: [Theme.star, Theme.sky, Theme.strawberry, Theme.lilac, Theme.scoopMint]
  readonly property int colorIndex: {
    let sum = 0
    for (let i = 0; i < name.length; ++i)
      sum += name.charCodeAt(i)
    return sum % palette.length
  }
  readonly property bool pictured: picture.status === Image.Ready

  width: size
  height: size
  radius: size / 2
  color: palette[colorIndex]
  border.width: Theme.outline
  border.color: Theme.ink
  Accessible.ignored: true

  RuText {
    anchors.centerIn: parent
    visible: !avatar.pictured
    kind: "title"
    text: avatar.name.charAt(0).toUpperCase()
    font.pixelSize: avatar.size * 0.45
    lineHeight: 1
    color: Theme.textMain
    wrapMode: Text.NoWrap
  }

  Image {
    id: picture
    anchors.fill: parent
    anchors.margins: avatar.border.width
    source: avatar.source
    sourceSize: Qt.size(avatar.size * 2, avatar.size * 2)
    fillMode: Image.PreserveAspectCrop
    asynchronous: true
    visible: false
  }
  // A shape filled with the picture keeps it round without a shader effect, which some phones render black.
  Shape {
    anchors.fill: picture
    visible: avatar.pictured
    preferredRendererType: Shape.CurveRenderer

    ShapePath {
      strokeColor: "transparent"
      fillItem: picture

      PathAngleArc {
        centerX: picture.width / 2
        centerY: picture.height / 2
        radiusX: picture.width / 2
        radiusY: picture.height / 2
        sweepAngle: 360
      }
    }
  }
}
