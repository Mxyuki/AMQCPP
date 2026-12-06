import QtQuick
import QtQuick.Layouts
import Amq

// The main way in: find a room or host one, with AMQ's multiplayer art on wide screens.
RuSurface {
  id: card

  property bool compact

  signal browseRooms
  signal hostRequested

  readonly property bool showArt: width >= 560

  implicitHeight: Math.max(body.implicitHeight + 2 * Theme.space5, showArt ? 176 : 0)
  shadowSize: Theme.shadowLarge
  fill: Theme.paper

  Item {
    id: artFrame
    visible: card.showArt
    x: parent.width - width - card.radius
    y: card.outlineWidth
    width: (parent.height - 2 * card.outlineWidth) * 0.8
    height: parent.height - 2 * card.outlineWidth
    clip: true

    Image {
      width: parent.width
      height: parent.height + card.outlineWidth
      source: Cdn.gameCategory("multiplayer")
      sourceSize.width: width * 2
      fillMode: Image.PreserveAspectCrop
      verticalAlignment: Image.AlignBottom
      asynchronous: true
      smooth: true
      mipmap: true
    }
  }

  ColumnLayout {
    id: body
    anchors.left: parent.left
    anchors.right: card.showArt ? artFrame.left : parent.right
    anchors.verticalCenter: parent.verticalCenter
    anchors.margins: Theme.space5
    spacing: Theme.space3

    RowLayout {
      spacing: Theme.space2

      Rectangle {
        width: 10
        height: 10
        radius: 5
        color: Theme.success
        border.width: 1
        border.color: Theme.ink
      }
      RuText {
        text: qsTr("Connected")
        kind: "label"
        color: Theme.success
      }
    }
    RuText {
      text: qsTr("Ready to join a room?")
      kind: "title"
      Layout.fillWidth: true
    }
    Flow {
      spacing: Theme.space3
      Layout.fillWidth: true

      RuButton {
        text: qsTr("Browse rooms")
        variant: "primary"
        iconName: "users"
        onClicked: card.browseRooms()
      }
      RuButton {
        text: qsTr("Host a room")
        iconName: "plus"
        onClicked: card.hostRequested()
      }
    }
  }
}
