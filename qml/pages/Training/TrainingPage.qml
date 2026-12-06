import QtQuick
import QtQuick.Layouts
import Amq

// Training decks: each one shows what is due today and how much of it is learned. Training a deck opens a solo
// room playing the songs due, as a custom quiz the app keeps up to date.
Item {
  id: page

  required property AmqController amq

  readonly property var training: amq.training
  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space4 : Theme.space6
  readonly property int maxContentWidth: 760

  DeckNameDialog {
    id: newDeckDialog
    title: qsTr("New deck")
    onAccepted: name => {
      const deckId = page.training.createDeck(name)
      if (deckId.length > 0)
        deckDialog.show(deckId)
    }
  }

  DeckDialog {
    id: deckDialog
    amq: page.amq
  }

  ColumnLayout {
    anchors.fill: parent
    anchors.margins: page.gutter
    spacing: Theme.space4

    RowLayout {
      spacing: Theme.space3
      Layout.fillWidth: true
      Layout.maximumWidth: page.maxContentWidth

      RuPageHeader {
        title: qsTr("Training")
        note: qsTr("%n deck(s).", "", page.training.decks.length)
        Layout.fillWidth: true
      }
      RuButton {
        text: qsTr("New deck")
        iconOnly: page.compact
        accessibleName: text
        iconName: "plus"
        variant: "primary"
        onClicked: newDeckDialog.show("")
      }
    }

    RuNotice {
      visible: page.training.status.length > 0
      kind: "info"
      title: qsTr("Training")
      text: page.training.status
      Layout.fillWidth: true
      Layout.maximumWidth: page.maxContentWidth
    }

    ColumnLayout {
      visible: page.training.decks.length === 0
      spacing: Theme.space2
      Layout.fillWidth: true
      Layout.maximumWidth: page.maxContentWidth

      RuText {
        text: qsTr("No decks yet")
        kind: "heading"
      }
      RuText {
        text: qsTr("Make a deck, add songs, train.")
        kind: "note"
        Layout.fillWidth: true
      }
    }

    RuFlickable {
      contentWidth: width
      contentHeight: deckList.implicitHeight + Theme.shadow
      Layout.fillWidth: true
      Layout.fillHeight: true
      Layout.maximumWidth: page.maxContentWidth

      ColumnLayout {
        id: deckList
        width: parent.width - Theme.shadow
        spacing: Theme.space3

        Repeater {
          model: page.training.decks

          delegate: DeckCard {
            required property var modelData

            amq: page.amq
            deck: modelData
            compact: page.compact
            Layout.fillWidth: true
            onOpenRequested: deckDialog.show(modelData.id)
          }
        }
      }
    }
  }
}
