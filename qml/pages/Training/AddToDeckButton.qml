import QtQuick
import QtQuick.Layouts
import Amq

// Puts songs in a training deck picked from a list, or in a new one: one song when annSongId is set, otherwise every
// song the library lists. The button says how many were new to the deck.
RuButton {
  id: button

  required property AmqController amq
  property int annSongId: -1
  property string feedback

  readonly property var training: amq.training

  function addTo(deckId) {
    menu.close()
    const added = annSongId >= 0 ? training.addSong(deckId, annSongId) : training.addLibraryResults(deckId)
    feedback = qsTr("+%n song(s)", "", added)
    feedbackTimer.restart()
  }

  text: feedback.length > 0 ? feedback : qsTr("Add to deck")
  iconName: "calendar"
  accessibleName: qsTr("Add to deck")
  onClicked: menu.toggle()

  Timer {
    id: feedbackTimer
    interval: 2500
    onTriggered: button.feedback = ""
  }

  DeckNameDialog {
    id: newDeckDialog
    title: qsTr("New deck")
    onAccepted: name => button.addTo(button.training.createDeck(name))
  }

  RuPopup {
    id: menu
    y: button.height + Theme.space2
    x: button.width - width
    width: 260
    padding: Theme.space3

    background: RuSurface {
      radius: Theme.radiusSticker
    }

    contentItem: RuPopupBody {
      spacing: Theme.space1

      RuFlickable {
        visible: button.training.decks.length > 0
        contentWidth: width
        contentHeight: deckList.implicitHeight
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(deckList.implicitHeight, 240)

        ColumnLayout {
          id: deckList
          width: parent.width
          spacing: 0

          Repeater {
            model: button.training.decks

            delegate: RuButton {
              required property var modelData

              text: modelData.name
              variant: "ghost"
              Layout.fillWidth: true
              onClicked: button.addTo(modelData.id)
            }
          }
        }
      }
      RuButton {
        text: qsTr("New deck")
        iconName: "plus"
        variant: "ghost"
        Layout.fillWidth: true
        onClicked: {
          menu.close()
          newDeckDialog.show("")
        }
      }
    }
  }
}
