import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// One deck in detail: its songs with where each one stands, how many songs a run and new songs a day hold, and
// renaming or deleting the deck. The list scrolls; the buttons stay in view.
Popup {
  id: dialog

  required property AmqController amq

  readonly property var training: amq.training
  property string deckId
  readonly property var deck: training.decks.find(entry => entry.id === deckId) || null
  readonly property var cards: cardsOf(training.decks, deckId)
  readonly property var stateNames: ({new: qsTr("New"), learning: qsTr("Missed"), review: qsTr("Review")})

  // The decks are passed so the binding reads the songs again whenever a deck changes.
  function cardsOf(decks, id) {
    return id.length > 0 ? training.cards(id) : []
  }

  function show(id) {
    deckId = id
    open()
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(560, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 560)
  height: Overlay.overlay ? (Overlay.overlay.height - Theme.safeTop - Theme.safeBottom) - 2 * Theme.space3 : 640
  padding: 0
  closePolicy: Popup.CloseOnEscape

  Overlay.modal: Rectangle { color: Theme.overlay }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  DeckNameDialog {
    id: renameDialog
    title: qsTr("Rename deck")
    onAccepted: name => dialog.training.renameDeck(dialog.deckId, name)
  }

  RuDialog {
    id: deleteDialog
    title: qsTr("Delete this deck?")
    text: qsTr("Its songs and progress go too.")
    confirmText: qsTr("Delete")
    onConfirmed: {
      dialog.training.deleteDeck(dialog.deckId)
      dialog.close()
    }
  }

  contentItem: ColumnLayout {
    spacing: 0

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true
      Layout.margins: Theme.space4
      Layout.bottomMargin: Theme.space2

      RuText {
        text: dialog.deck ? dialog.deck.name : ""
        kind: "title"
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      RuButton {
        iconOnly: true
        iconName: "edit"
        accessibleName: qsTr("Rename deck")
        variant: "ghost"
        onClicked: renameDialog.show(dialog.deck ? dialog.deck.name : "")
      }
      RuButton {
        iconOnly: true
        iconName: "trash"
        accessibleName: qsTr("Delete deck")
        variant: "ghost"
        enabled: !(dialog.training.busy && dialog.training.activeDeckId === dialog.deckId)
        onClicked: deleteDialog.open()
      }
    }

    ColumnLayout {
      spacing: Theme.space2
      Layout.fillWidth: true
      Layout.leftMargin: Theme.space4
      Layout.rightMargin: Theme.space4

      RuStepper {
        label: qsTr("Songs per run")
        from: 5
        to: 250
        step: 5
        value: dialog.deck ? dialog.deck.runSize : 20
        Layout.fillWidth: true
        onMoved: dialog.training.setRunSize(dialog.deckId, value)
      }
      RuStepper {
        label: qsTr("New songs a day")
        from: 0
        to: 200
        step: 5
        value: dialog.deck ? dialog.deck.newPerDay : 20
        Layout.fillWidth: true
        onMoved: dialog.training.setNewPerDay(dialog.deckId, value)
      }
      RuText {
        text: qsTr("%n song(s)", "", dialog.cards.length)
        kind: "field"
        Layout.topMargin: Theme.space2
      }
    }

    ListView {
      id: list
      clip: true
      model: dialog.cards
      boundsBehavior: Flickable.StopAtBounds
      Layout.fillWidth: true
      Layout.fillHeight: true
      Layout.leftMargin: Theme.space4
      Layout.rightMargin: Theme.space3
      ScrollBar.vertical: ScrollBar {}

      delegate: RowLayout {
        id: row

        required property var modelData

        width: ListView.view.width - Theme.space2
        spacing: Theme.space2

        ColumnLayout {
          spacing: 0
          Layout.fillWidth: true
          Layout.topMargin: Theme.space1
          Layout.bottomMargin: Theme.space1

          RuText {
            text: row.modelData.anime
            kind: "label"
            elide: Text.ElideRight
            maximumLineCount: 1
            Layout.fillWidth: true
          }
          RuText {
            text: [row.modelData.kindCode, row.modelData.name, row.modelData.artist].filter(part => part.length > 0)
                                                                                     .join(" · ")
            kind: "meta"
            elide: Text.ElideRight
            maximumLineCount: 1
            Layout.fillWidth: true
          }
        }
        ColumnLayout {
          spacing: 0

          RuText {
            text: dialog.stateNames[row.modelData.state]
            kind: "meta"
            font.weight: Font.ExtraBold
            color: row.modelData.state === "learning" ? Theme.danger
                 : row.modelData.state === "review" ? Theme.success : Theme.focus
            Layout.alignment: Qt.AlignRight
          }
          RuText {
            text: row.modelData.due
            kind: "meta"
            Layout.alignment: Qt.AlignRight
          }
        }
        RuButton {
          iconOnly: true
          iconName: "close"
          accessibleName: qsTr("Remove %1").arg(row.modelData.name)
          variant: "ghost"
          onClicked: dialog.training.removeSong(dialog.deckId, row.modelData.annSongId)
        }
      }

      ColumnLayout {
        anchors.centerIn: parent
        visible: list.count === 0
        spacing: Theme.space3

        RuText {
          text: qsTr("No songs yet.")
          kind: "note"
          Layout.alignment: Qt.AlignHCenter
        }
        RuButton {
          text: qsTr("Search the library")
          iconName: "search"
          variant: "primary"
          Layout.alignment: Qt.AlignHCenter
          onClicked: addButton.searchLibrary()
        }
      }
    }

    Rectangle {
      height: Theme.outline
      color: Theme.ink
      Layout.fillWidth: true
    }
    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true
      Layout.margins: Theme.space3

      AddSongsButton {
        id: addButton
        amq: dialog.amq
        deckId: dialog.deckId
      }
      Item {
        Layout.fillWidth: true
      }
      RuButton {
        text: qsTr("Close")
        variant: "primary"
        onClicked: dialog.close()
      }
    }
  }
}
