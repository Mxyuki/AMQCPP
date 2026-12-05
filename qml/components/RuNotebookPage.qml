import QtQuick
import QtQuick.Layouts
import Amq

// A ruled sheet bound on the left, for forms and notes. Children are stacked in a column.
Item {
  id: page

  property int marginLeft: 44
  property int padding: Theme.space5
  readonly property int ruleSpacing: 28
  property alias spacing: column.spacing
  default property alias content: column.data

  implicitWidth: column.implicitWidth + marginLeft + padding
  implicitHeight: column.implicitHeight + 2 * padding

  Rectangle {
    x: Theme.shadow
    y: Theme.shadow
    width: parent.width
    height: parent.height
    color: Theme.ink
    topLeftRadius: Theme.radiusPageSpine
    bottomLeftRadius: Theme.radiusPageSpine
    topRightRadius: Theme.radiusPageEdge
    bottomRightRadius: Theme.radiusPageEdge
  }
  Rectangle {
    id: sheet
    anchors.fill: parent
    color: Theme.paper
    border.width: Theme.outline
    border.color: Theme.ink
    topLeftRadius: Theme.radiusPageSpine
    bottomLeftRadius: Theme.radiusPageSpine
    topRightRadius: Theme.radiusPageEdge
    bottomRightRadius: Theme.radiusPageEdge
    clip: true

    Canvas {
      anchors.fill: parent
      onWidthChanged: requestPaint()
      onHeightChanged: requestPaint()
      Connections {
        target: Theme
        function onRuledLineChanged() { requestPaint() }
      }
      onPaint: {
        const context = getContext("2d")
        context.clearRect(0, 0, width, height)
        context.strokeStyle = Theme.ruledLine
        context.lineWidth = 1
        context.beginPath()
        for (let y = 10 + page.ruleSpacing; y < height; y += page.ruleSpacing) {
          context.moveTo(0, y + 0.5)
          context.lineTo(width, y + 0.5)
        }
        context.stroke()
      }
    }
    Rectangle {
      x: page.marginLeft - 16
      width: 1.5
      height: parent.height
      color: Theme.marginLine
    }
  }

  ColumnLayout {
    id: column
    x: page.marginLeft
    y: page.padding
    width: page.width - page.marginLeft - page.padding
    spacing: Theme.space4
  }
}
