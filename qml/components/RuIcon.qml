import QtQuick
import QtQuick.Shapes
import Amq

// A kit line icon in any color, drawn from its path data on a 24-unit grid.
Item {
  id: icon

  property string name
  property color color: Theme.textMain
  property int size: 16
  readonly property real gridSize: 24
  readonly property real strokeWidth: 2

  implicitWidth: size
  implicitHeight: size

  Shape {
    width: icon.gridSize
    height: icon.gridSize
    scale: icon.size / icon.gridSize
    transformOrigin: Item.TopLeft
    preferredRendererType: Shape.CurveRenderer

    ShapePath {
      strokeColor: icon.color
      strokeWidth: icon.strokeWidth
      fillColor: "transparent"
      capStyle: ShapePath.RoundCap
      joinStyle: ShapePath.RoundJoin

      PathSvg {
        path: IconPaths.path(icon.name)
      }
    }
  }
}
