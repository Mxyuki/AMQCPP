import QtQuick
import QtQuick.Layouts
import Amq

// One deck: what is due today (new, missed, to review), how much is learned, and the buttons to train, add songs
// and open its songs.
RuSurface {
  id: card

  required property AmqController amq
  required property var deck
  property bool compact: false

  readonly property var training: amq.training
  readonly property bool active: training.activeDeckId === deck.id

  signal openRequested

  implicitHeight: body.implicitHeight + 2 * Theme.space4

  component Count: ColumnLayout {
    property alias value: number.text
    property alias label: caption.text
    property color tint: Theme.textMain

    spacing: 0

    RuText {
      id: number
      kind: "title"
      color: parent.tint
      font.pixelSize: Theme.sizeLg
      Layout.alignment: Qt.AlignHCenter
    }
    RuText {
      id: caption
      kind: "meta"
      Layout.alignment: Qt.AlignHCenter
    }
  }

  ColumnLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space4
    spacing: Theme.space3

    RowLayout {
      spacing: Theme.space3
      Layout.fillWidth: true

      ColumnLayout {
        spacing: 2
        Layout.fillWidth: true

        RuText {
          text: card.deck.name
          kind: "heading"
          elide: Text.ElideRight
          maximumLineCount: 1
          Layout.fillWidth: true
        }
        RuText {
          text: card.deck.retention >= 0
                ? qsTr("%n song(s) · %1% right", "", card.deck.total).arg(card.deck.retention)
                : qsTr("%n song(s)", "", card.deck.total)
          kind: "meta"
          Layout.fillWidth: true
        }
      }
      RuButton {
        iconOnly: true
        iconName: "rows"
        accessibleName: qsTr("Deck songs")
        variant: "ghost"
        onClicked: card.openRequested()
      }
    }

    RowLayout {
      spacing: Theme.space5
      Layout.fillWidth: true

      Count {
        value: card.deck.dueNew
        label: qsTr("New")
        tint: Theme.focus
      }
      Count {
        value: card.deck.dueLearning
        label: qsTr("Missed")
        tint: Theme.danger
      }
      Count {
        value: card.deck.dueReview
        label: qsTr("Review")
        tint: Theme.success
      }
      Item {
        Layout.fillWidth: true
      }
    }

    ColumnLayout {
      spacing: Theme.space1
      Layout.fillWidth: true

      RuProgress {
        value: card.deck.learned / 100
        Layout.fillWidth: true
      }
      RuText {
        text: qsTr("%1% learned · %n mature", "", card.deck.mature).arg(card.deck.learned)
        kind: "meta"
        Layout.fillWidth: true
      }
    }

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuButton {
        text: card.deck.dueTotal > 0 ? qsTr("Train · %1").arg(card.deck.dueTotal) : qsTr("Done today")
        iconName: "play"
        variant: "primary"
        busy: card.active && card.training.busy
        enabled: card.deck.dueTotal > 0 && !card.training.busy && card.amq.connected
        onClicked: card.training.train(card.deck.id)
      }
      AddSongsButton {
        amq: card.amq
        deckId: card.deck.id
        iconOnly: card.compact
      }
      Item {
        Layout.fillWidth: true
      }
    }
  }
}
