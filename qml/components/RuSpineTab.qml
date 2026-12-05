import QtQuick
import QtQuick.Layouts
import Amq

// A main navigation destination. In the sidebar it is a row, in the compact bottom bar a stacked icon and label.
Item {
  id: tab

  property string text
  property string iconName
  property bool selected: false
  property bool stacked: false
  property string badge
  property color badgeColor: Theme.strawberry

  signal clicked

  implicitWidth: layout.implicitWidth + 2 * Theme.space3
  implicitHeight: stacked ? Theme.hitTarget + Theme.space4 : Theme.hitTarget + 4
  activeFocusOnTab: true
  Accessible.role: Accessible.PageTab
  Accessible.name: text
  Accessible.selected: selected
  Accessible.onPressAction: clicked()
  Keys.onReturnPressed: clicked()
  Keys.onSpacePressed: clicked()

  Rectangle {
    anchors.fill: parent
    radius: Theme.radiusSticker
    color: tab.selected ? Theme.paper : (area.containsMouse ? Theme.mauveSoft : "transparent")
    border.width: tab.selected ? Theme.outlineThin : 0
    border.color: Theme.ink
  }
  Rectangle {
    anchors.fill: parent
    anchors.margins: -3
    radius: Theme.radiusSticker + 3
    color: "transparent"
    border.width: 2
    border.color: Theme.focus
    visible: tab.activeFocus
  }

  GridLayout {
    id: layout
    anchors.centerIn: parent
    width: parent.width - 2 * Theme.space3
    columns: tab.stacked ? 1 : 3
    rowSpacing: 2
    columnSpacing: Theme.space3

    RuIcon {
      name: tab.iconName
      size: 18
      color: tab.selected ? Theme.textMain : Theme.textSoft
      Layout.alignment: tab.stacked ? Qt.AlignHCenter : Qt.AlignVCenter
    }
    RuText {
      text: tab.text
      kind: "label"
      font.pixelSize: tab.stacked ? Theme.sizeXs : Theme.sizeMd
      wrapMode: Text.NoWrap
      horizontalAlignment: tab.stacked ? Text.AlignHCenter : Text.AlignLeft
      Layout.fillWidth: true
      Layout.alignment: tab.stacked ? Qt.AlignHCenter : Qt.AlignVCenter
    }
    Rectangle {
      visible: tab.selected && !tab.stacked
      width: 8
      height: 8
      radius: 4
      color: Theme.strawberry
      border.width: 1
      border.color: Theme.ink
    }
  }

  Rectangle {
    visible: tab.badge.length > 0
    x: tab.stacked ? tab.width / 2 + 6 : tab.width - width - (tab.selected ? Theme.space6 : Theme.space3)
    y: tab.stacked ? 2 : (tab.height - height) / 2
    width: Math.max(height, badgeText.implicitWidth + Theme.space2)
    height: 20
    radius: height / 2
    color: tab.badgeColor
    border.width: Theme.outlineThin
    border.color: Theme.ink

    RuText {
      id: badgeText
      anchors.centerIn: parent
      text: tab.badge
      kind: "label"
      font.pixelSize: Theme.sizeXs
      color: Theme.ink
      wrapMode: Text.NoWrap
    }
  }

  MouseArea {
    id: area
    anchors.fill: parent
    hoverEnabled: true
    cursorShape: Qt.PointingHandCursor
    onClicked: tab.clicked()
  }
}
