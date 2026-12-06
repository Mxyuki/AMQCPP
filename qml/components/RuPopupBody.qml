import QtQuick
import QtQuick.Layouts
import Amq

// The content of a popup, in a column that scrolls once the window is too short to show it whole.
RuFlickable {
  id: body

  default property alias content: column.data
  property alias spacing: column.spacing

  implicitWidth: column.implicitWidth
  implicitHeight: column.implicitHeight
  contentWidth: width
  contentHeight: column.implicitHeight

  ColumnLayout {
    id: column
    width: body.width
  }
}
