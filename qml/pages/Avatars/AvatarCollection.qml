import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Every skin in one grid: the player's own by default, or favorites, the whole shop, or what is still missing;
// narrowed by a search and a ticket tier.
ColumnLayout {
  id: collection

  required property AmqController amq

  readonly property var skins: amq.avatars.skins
  readonly property int minTileWidth: 132
  readonly property var tiers: [
    { tier: -1, text: qsTr("All tiers") },
    { tier: 4, text: qsTr("Legendary") },
    { tier: 3, text: qsTr("Epic") },
    { tier: 2, text: qsTr("Rare") },
    { tier: 1, text: qsTr("Common") },
    { tier: 0, text: qsTr("Shop only") }
  ]

  signal skinPicked(int avatarId, int colorId)

  spacing: Theme.space3

  RuField {
    labelVisible: false
    placeholderText: qsTr("Search avatars")
    leadingIcon: "search"
    Layout.fillWidth: true
    onDisplayTextChanged: collection.skins.search = displayText
  }

  RuTabs {
    model: [qsTr("Owned"), qsTr("Favorites"), qsTr("All"), qsTr("Missing")]
    currentIndex: collection.skins.scope
    Layout.fillWidth: true
    onActivated: index => collection.skins.scope = index
  }

  Flow {
    spacing: Theme.space2
    Layout.fillWidth: true

    Repeater {
      model: collection.tiers

      delegate: Rectangle {
        id: pill

        required property var modelData
        readonly property bool selected: collection.skins.tier === modelData.tier

        width: pillRow.implicitWidth + 2 * Theme.space3
        height: Theme.touch ? 36 : 30
        radius: height / 2
        color: selected ? (modelData.tier > 0 ? Theme.tierColor(modelData.tier) : Theme.blond) : Theme.paper
        border.width: selected ? Theme.outline : Theme.outlineThin
        border.color: selected ? Theme.ink : Theme.lineStrong
        Accessible.role: Accessible.RadioButton
        Accessible.name: modelData.text
        Accessible.checked: selected

        RowLayout {
          id: pillRow
          anchors.centerIn: parent
          spacing: Theme.space1

          RuPicture {
            visible: pill.modelData.tier > 0
            source: Cdn.ticket(Math.max(1, pill.modelData.tier), 30)
            size: 18
          }
          RuText {
            text: pill.modelData.text
            kind: "label"
            font.pixelSize: Theme.sizeSm
            color: pill.selected && pill.modelData.tier >= 2 ? "#FFFFFF" : Theme.textMain
            wrapMode: Text.NoWrap
          }
        }
        MouseArea {
          anchors.fill: parent
          cursorShape: Qt.PointingHandCursor
          onClicked: collection.skins.tier = pill.modelData.tier
        }
      }
    }
  }

  RuText {
    text: qsTr("%n skin(s)", "", collection.skins.count)
    kind: "meta"
  }

  Item {
    Layout.fillWidth: true
    Layout.fillHeight: true

    RuText {
      visible: collection.skins.count === 0
      anchors.centerIn: parent
      text: qsTr("No skin here.")
      kind: "note"
    }

    GridView {
      id: grid

      readonly property int columns: Math.max(2, Math.floor(width / collection.minTileWidth))

      anchors.fill: parent
      clip: true
      model: collection.skins
      cellWidth: Math.floor(width / columns)
      cellHeight: Math.round(cellWidth * 1.42)
      boundsBehavior: Flickable.StopAtBounds
      cacheBuffer: cellHeight * 2
      ScrollBar.vertical: ScrollBar {}

      delegate: Item {
        id: cell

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

        width: grid.cellWidth
        height: grid.cellHeight

        SkinTile {
          anchors.fill: parent
          anchors.margins: Theme.space1
          avatarId: cell.avatarId
          colorId: cell.colorId
          title: cell.title
          colorName: cell.colorName
          tier: cell.tier
          picture: cell.picture
          background: cell.background
          owned: cell.owned
          favorite: cell.favorite
          sizeModifier: cell.sizeModifier
          onClicked: collection.skinPicked(cell.avatarId, cell.colorId)
        }
      }
    }
  }
}
