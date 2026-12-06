import QtQuick
import QtQuick.Layouts
import Amq

// Today's ranked game or themed quiz: its state, the countdown to the next region's start, every region's time in
// the player's own zone, and the way in (Novice or Expert for ranked).
RuSurface {
  id: card

  required property AmqController amq

  readonly property var ranked: amq.ranked
  readonly property bool joining: amq.rooms.joining

  signal scheduleRequested

  implicitHeight: body.implicitHeight + 2 * Theme.space5

  ColumnLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space5
    spacing: Theme.space3

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuIcon {
        name: card.ranked.themed ? "star" : "diamond"
        size: 22
        color: card.ranked.themed ? Theme.strawberry : Theme.textMain
      }
      RuText {
        text: card.ranked.title
        kind: "title"
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
    }

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuText {
        text: card.ranked.countdown.length > 0 ? qsTr("%1 in").arg(card.ranked.nextRegion)
                                               : qsTr("%1 playing").arg(card.ranked.nextRegion)
        kind: "label"
        color: Theme.textSoft
      }
      RuText {
        visible: card.ranked.countdown.length > 0
        text: card.ranked.countdown
        kind: "heading"
        font.family: Theme.fontFile
      }
      Item {
        Layout.fillWidth: true
      }
      RuChip {
        visible: card.ranked.stateText.length > 0
        text: card.ranked.stateText
        color: card.ranked.live ? Theme.scoopMint : Theme.blond
      }
    }

    RowLayout {
      spacing: Theme.space2
      uniformCellSizes: true
      Layout.fillWidth: true

      Repeater {
        model: card.ranked.series

        delegate: RankedSeriesChip {
          required property var modelData
          name: modelData.name
          time: modelData.time
          day: modelData.day
          highlighted: modelData.next || modelData.playing
          Layout.fillWidth: true
          Layout.maximumWidth: 160
        }
      }
      Item {
        visible: card.width > 600
        Layout.fillWidth: true
      }
    }

    RuText {
      visible: card.amq.rooms.error.length > 0
      text: card.amq.rooms.error
      kind: "meta"
      color: Theme.danger
      Layout.fillWidth: true
    }

    Flow {
      spacing: Theme.space3
      Layout.fillWidth: true

      RuButton {
        visible: !card.ranked.themed
        text: qsTr("Novice")
        variant: "primary"
        enabled: card.ranked.joinable && card.ranked.noviceOpen && !card.joining
        onClicked: card.ranked.join("novice")
      }
      RuButton {
        visible: !card.ranked.themed
        text: qsTr("Expert")
        variant: "primary"
        enabled: card.ranked.joinable && card.ranked.expertOpen && !card.joining
        onClicked: card.ranked.join("expert")
      }
      RuButton {
        visible: card.ranked.themed
        text: qsTr("Join")
        variant: "primary"
        enabled: card.ranked.joinable && !card.joining
        onClicked: card.ranked.join("expert")
      }
      RuButton {
        text: qsTr("Schedule")
        iconName: "calendar"
        onClicked: card.scheduleRequested()
      }
    }
  }
}
