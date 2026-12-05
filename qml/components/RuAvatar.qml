import QtQuick
import QtQuick.Window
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
  // A fill texture is laid out at its pixel size over the screen's pixel ratio: scale it to cover the circle.
  readonly property real textureWidth: picture.implicitWidth / Screen.devicePixelRatio
  readonly property real textureHeight: picture.implicitHeight / Screen.devicePixelRatio
  readonly property real coverScale: textureWidth > 0 && textureHeight > 0
                                     ? Math.max(picture.width / textureWidth, picture.height / textureHeight) : 1
  readonly property real coverX: (picture.width - textureWidth * coverScale) / 2
  readonly property real coverY: (picture.height - textureHeight * coverScale) / 2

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
    sourceSize: Qt.size(avatar.size * Screen.devicePixelRatio, avatar.size * Screen.devicePixelRatio)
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
      fillTransform: Qt.matrix4x4(avatar.coverScale, 0, 0, avatar.coverX,
                                  0, avatar.coverScale, 0, avatar.coverY,
                                  0, 0, 1, 0,
                                  0, 0, 0, 1)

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
