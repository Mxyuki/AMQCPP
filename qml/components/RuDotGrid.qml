import QtQuick
import Amq

// The notebook dots that sit behind every page.
Canvas {
  id: grid

  readonly property int spacing: 22
  readonly property real radius: 1.2

  onWidthChanged: requestPaint()
  onHeightChanged: requestPaint()
  Connections {
    target: Theme
    function onDotChanged() { grid.requestPaint() }
  }

  onPaint: {
    const context = getContext("2d")
    context.clearRect(0, 0, width, height)
    context.fillStyle = Theme.dot
    context.beginPath()
    for (let y = spacing / 2; y < height; y += spacing) {
      for (let x = spacing / 2; x < width; x += spacing) {
        context.moveTo(x + radius, y)
        context.arc(x, y, radius, 0, 2 * Math.PI)
      }
    }
    context.fill()
  }
}
