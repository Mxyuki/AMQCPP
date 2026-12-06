import QtQuick
import QtQuick.Layouts
import Amq

// One skin in the collection grid: the avatar on its background, a tier stripe, and a heart on favorites.
// Skins the player lacks are faded.
Item {
  id: tile

  required property int avatarId
  required property int colorId
  required property string title
  required property string colorName
  required property int tier
  required property url picture
  required property url background
  required property bool owned
  required property bool favorite
  required property int sizeModifier

  signal clicked

  readonly property bool lifted: area.containsMouse && !area.pressed
  readonly property int inset: Theme.space1 + Theme.outline

  activeFocusOnTab: true
  Accessible.role: Accessible.Button
  Accessible.name: title + " " + colorName
  Accessible.onPressAction: clicked()
  Keys.onReturnPressed: clicked()

  RuSurface {
    id: card
    anchors.fill: parent
    anchors.rightMargin: Theme.shadow
    anchors.bottomMargin: Theme.shadow
    radius: Theme.radiusSmall
    shadowSize: area.pressed ? 0 : (tile.lifted ? Theme.shadowLarge : Theme.shadow)
    fill: tile.owned ? Theme.paper : Theme.sunken

    Item {
      id: frame
      x: tile.inset
      y: tile.inset
      width: parent.width - 2 * tile.inset
      height: parent.height - caption.height - 2 * tile.inset
      clip: true
      opacity: tile.owned ? 1 : 0.45

      Image {
        anchors.fill: parent
        source: tile.background
        sourceSize.width: width * 2
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
      }
      AvatarFigure {
        anchors.fill: parent
        source: tile.picture
        sizeModifier: tile.sizeModifier
        animate: false
      }
    }
    Rectangle {
      visible: tile.tier > 0
      x: frame.x
      y: frame.y + frame.height - height
      width: frame.width
      height: 4
      color: Theme.tierColor(tile.tier)
    }
    RuPicture {
      visible: tile.tier > 0
      x: frame.x + Theme.space1
      y: frame.y + Theme.space1
      source: tile.tier > 0 ? Cdn.ticket(tile.tier, 50) : ""
      size: 22
    }
    RuIcon {
      visible: tile.favorite
      x: frame.x + frame.width - width - Theme.space1
      y: frame.y + Theme.space1
      name: "heart"
      size: 18
      color: Theme.thread
    }

    ColumnLayout {
      id: caption
      x: Theme.space2
      y: parent.height - height - Theme.space1 - Theme.outline
      width: parent.width - 2 * Theme.space2
      spacing: 0

      RuText {
        text: tile.title
        kind: "label"
        singleLine: true
        wrapMode: Text.NoWrap
        elide: Text.ElideRight
        Layout.fillWidth: true
      }
      RuText {
        text: tile.colorName
        kind: "meta"
        singleLine: true
        wrapMode: Text.NoWrap
        elide: Text.ElideRight
        Layout.fillWidth: true
      }
    }
  }

  MouseArea {
    id: area
    anchors.fill: parent
    hoverEnabled: true
    cursorShape: Qt.PointingHandCursor
    onClicked: tile.clicked()
  }
}
