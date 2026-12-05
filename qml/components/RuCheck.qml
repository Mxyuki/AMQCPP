import QtQuick
import QtQuick.Layouts
import Amq

Item {
  id: check

  property string text
  property bool checked: false

  signal toggled

  implicitWidth: row.implicitWidth
  implicitHeight: Math.max(28, Theme.hitTarget - 8)
  activeFocusOnTab: true
  opacity: enabled ? 1 : 0.5
  Accessible.role: Accessible.CheckBox
  Accessible.name: text
  Accessible.checked: checked
  Accessible.onToggleAction: flip()

  function flip() {
    if (!enabled)
      return
    checked = !checked
    toggled()
  }

  Keys.onSpacePressed: flip()

  RowLayout {
    id: row
    spacing: Theme.space2
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.verticalCenter: parent.verticalCenter

    Rectangle {
      width: 20
      height: 20
      radius: 5
      color: check.checked ? Theme.star : Theme.paper
      border.width: Theme.outline
      border.color: Theme.ink
      rotation: check.checked ? -6 : 0

      Behavior on rotation { NumberAnimation { duration: 200; easing.type: Easing.OutBack } }

      Rectangle {
        anchors.fill: parent
        anchors.margins: -4
        radius: 8
        color: "transparent"
        border.width: 2
        border.color: Theme.focus
        visible: check.activeFocus
      }
      RuIcon {
        anchors.centerIn: parent
        name: "check"
        size: 14
        color: Theme.ink
        visible: check.checked
      }
    }
    RuText {
      text: check.text
      Layout.fillWidth: true
    }
  }

  MouseArea {
    anchors.fill: parent
    cursorShape: Qt.PointingHandCursor
    onClicked: check.flip()
  }
}
