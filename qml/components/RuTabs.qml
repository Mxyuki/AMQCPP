import QtQuick
import Amq

// Switches between views of the same object. model is a list of titles.
Flow {
  id: tabs

  property var model: []
  property int currentIndex: 0

  spacing: Theme.space2

  Repeater {
    model: tabs.model

    delegate: Item {
      id: tab

      required property int index
      required property string modelData

      readonly property bool selected: tabs.currentIndex === index

      width: label.implicitWidth + 2 * Theme.space4
      height: Theme.hitTarget
      activeFocusOnTab: true
      Accessible.role: Accessible.PageTab
      Accessible.name: modelData
      Accessible.selected: selected
      Keys.onReturnPressed: tabs.currentIndex = index
      Keys.onSpacePressed: tabs.currentIndex = index
      Keys.onLeftPressed: tabs.currentIndex = Math.max(0, index - 1)
      Keys.onRightPressed: tabs.currentIndex = Math.min(tabs.model.length - 1, index + 1)

      RuSurface {
        anchors.fill: parent
        radius: Theme.radiusPill
        outlineWidth: Theme.outlineThin
        fill: tab.selected ? Theme.star : (area.containsMouse ? Theme.blond : Theme.paper)
        shadowSize: tab.selected ? Theme.shadowSmall : 0
      }
      Rectangle {
        anchors.fill: parent
        anchors.margins: -3
        radius: height / 2
        color: "transparent"
        border.width: 2
        border.color: Theme.focus
        visible: tab.activeFocus
      }
      RuText {
        id: label
        anchors.centerIn: parent
        text: tab.modelData
        kind: "label"
        font.pixelSize: Theme.sizeMd
        wrapMode: Text.NoWrap
      }
      MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: tabs.currentIndex = tab.index
      }
    }
  }
}
