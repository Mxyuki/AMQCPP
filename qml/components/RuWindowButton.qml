import QtQuick
import QtQuick.Controls.Basic
import Amq

// A title bar button. glyph: minimize, maximize, restore, close.
Rectangle {
  id: button

  property string glyph
  property string label

  signal clicked

  readonly property bool isClose: glyph === "close"
  readonly property color glyphColor: isClose && area.containsMouse ? Theme.paper : Theme.textMain
  readonly property int glyphSize: 11

  implicitWidth: 46
  implicitHeight: Theme.titleBarHeight
  color: {
    if (!area.containsMouse)
      return "transparent"
    return isClose ? Theme.danger : Theme.blond
  }
  Accessible.role: Accessible.Button
  Accessible.name: label
  Accessible.onPressAction: clicked()

  RuIcon {
    anchors.centerIn: parent
    visible: glyph === "minimize" || isClose
    name: isClose ? "close" : "minus"
    size: 16
    color: button.glyphColor
  }
  Rectangle {
    anchors.centerIn: parent
    visible: glyph === "maximize"
    width: button.glyphSize
    height: button.glyphSize
    radius: 2
    color: "transparent"
    border.width: Theme.outlineThin
    border.color: button.glyphColor
  }
  Item {
    anchors.centerIn: parent
    visible: glyph === "restore"
    width: button.glyphSize + 2
    height: button.glyphSize + 2

    Rectangle {
      x: 2
      width: button.glyphSize - 2
      height: button.glyphSize - 2
      radius: 2
      color: "transparent"
      border.width: Theme.outlineThin
      border.color: button.glyphColor
    }
    Rectangle {
      y: 2
      width: button.glyphSize - 2
      height: button.glyphSize - 2
      radius: 2
      color: Theme.mauve
      border.width: Theme.outlineThin
      border.color: button.glyphColor
    }
  }

  MouseArea {
    id: area
    anchors.fill: parent
    hoverEnabled: true
    onClicked: button.clicked()
  }
  ToolTip.text: label
  ToolTip.visible: area.containsMouse
  ToolTip.delay: 600
}
