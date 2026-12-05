import QtQuick
import Amq

// Invisible grips on the edges and corners of a frameless window, so it can still be resized.
Item {
  id: edges

  readonly property var window: Window.window
  readonly property int grip: 6
  readonly property var grips: [
    {edge: Qt.LeftEdge, cursor: Qt.SizeHorCursor},
    {edge: Qt.RightEdge, cursor: Qt.SizeHorCursor},
    {edge: Qt.TopEdge, cursor: Qt.SizeVerCursor},
    {edge: Qt.BottomEdge, cursor: Qt.SizeVerCursor},
    {edge: Qt.LeftEdge | Qt.TopEdge, cursor: Qt.SizeFDiagCursor},
    {edge: Qt.RightEdge | Qt.BottomEdge, cursor: Qt.SizeFDiagCursor},
    {edge: Qt.RightEdge | Qt.TopEdge, cursor: Qt.SizeBDiagCursor},
    {edge: Qt.LeftEdge | Qt.BottomEdge, cursor: Qt.SizeBDiagCursor}
  ]

  visible: window.visibility === Window.Windowed

  Repeater {
    model: edges.grips

    delegate: Item {
      id: handle

      required property var modelData

      readonly property bool atLeft: modelData.edge & Qt.LeftEdge
      readonly property bool atRight: modelData.edge & Qt.RightEdge
      readonly property bool atTop: modelData.edge & Qt.TopEdge
      readonly property bool atBottom: modelData.edge & Qt.BottomEdge

      x: atLeft ? 0 : (atRight ? edges.width - edges.grip : edges.grip)
      y: atTop ? 0 : (atBottom ? edges.height - edges.grip : edges.grip)
      width: atLeft || atRight ? edges.grip : edges.width - 2 * edges.grip
      height: atTop || atBottom ? edges.grip : edges.height - 2 * edges.grip

      HoverHandler {
        cursorShape: handle.modelData.cursor
      }
      DragHandler {
        target: null
        onActiveChanged: if (active) edges.window.startSystemResize(handle.modelData.edge)
      }
    }
  }
}
