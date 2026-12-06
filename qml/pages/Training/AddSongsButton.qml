import QtCore
import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts
import Amq

// Adds songs to a deck: a search in the library (every song it lists), a JSON file (AnisongDB, or this app's
// exports), or the songs of a past game. The button says how many were new to the deck.
RuButton {
  id: button

  required property AmqController amq
  required property string deckId
  property string feedback

  readonly property var training: amq.training

  function searchLibrary() {
    picker.show(deckId)
  }

  function report(added) {
    feedback = added < 0 ? qsTr("No songs found") : qsTr("+%n song(s)", "", added)
    feedbackTimer.restart()
  }

  text: feedback.length > 0 ? feedback : qsTr("Add songs")
  iconName: "plus"
  accessibleName: qsTr("Add songs")
  onClicked: menu.toggle()

  Timer {
    id: feedbackTimer
    interval: 2500
    onTriggered: button.feedback = ""
  }

  RuPopup {
    id: menu
    y: button.height + Theme.space2
    x: Math.min(0, button.width - width)
    width: 280
    padding: Theme.space3

    background: RuSurface {
      radius: Theme.radiusSticker
    }

    contentItem: RuPopupBody {
      spacing: Theme.space2

      RuButton {
        text: qsTr("Search the library")
        iconName: "search"
        variant: "ghost"
        Layout.fillWidth: true
        onClicked: {
          menu.close()
          button.searchLibrary()
        }
      }
      RuButton {
        text: qsTr("JSON file")
        iconName: "folder"
        variant: "ghost"
        Layout.fillWidth: true
        onClicked: {
          menu.close()
          openDialog.open()
        }
      }
      RuText {
        visible: button.amq.history.games.length > 0
        text: qsTr("From a game")
        kind: "field"
        Layout.topMargin: Theme.space1
      }
      RuFlickable {
        visible: button.amq.history.games.length > 0
        contentWidth: width
        contentHeight: gameList.implicitHeight
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(gameList.implicitHeight, 220)

        ColumnLayout {
          id: gameList
          width: parent.width
          spacing: 0

          Repeater {
            model: button.amq.history.games

            delegate: RuButton {
              required property int index
              required property var modelData

              text: qsTr("%1 · %2").arg(Qt.formatDate(modelData.played, Locale.ShortFormat))
                                   .arg(modelData.roomName)
              variant: "ghost"
              Layout.fillWidth: true
              onClicked: {
                menu.close()
                button.report(button.training.addGame(button.deckId, index))
              }
            }
          }
        }
      }
    }
  }

  LibraryPickerDialog {
    id: picker
    amq: button.amq
    onAdded: count => button.report(count)
  }

  FileDialog {
    id: openDialog
    fileMode: FileDialog.OpenFile
    nameFilters: [qsTr("JSON files (*.json)")]
    currentFolder: StandardPaths.writableLocation(StandardPaths.DownloadLocation)
    onAccepted: button.report(button.training.importFile(button.deckId, selectedFile))
  }
}
