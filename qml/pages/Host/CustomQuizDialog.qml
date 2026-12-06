import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Hosts a custom quiz: browse the quizzes by category, pick one, then choose how to play it. In selecting mode it
// only hands the picked quiz back, for a room that already exists. The list and the form scroll; the buttons stay
// in view.
Popup {
  id: dialog

  required property AmqController amq

  readonly property var browser: amq.customQuizzes
  readonly property var categories: ["official", "public", "favorites", "mine", "friends"]
  readonly property var categoryNames: [qsTr("Official"), qsTr("Public"), qsTr("Favorites"), qsTr("Mine"),
                                         qsTr("Friends")]
  readonly property bool choosing: chosen.quizId === undefined
  readonly property bool busy: amq.rooms.joining

  property var chosen: ({})
  property bool selecting: false

  signal quizSelected(int quizId, string name)

  function show() {
    selecting = false
    chosen = {}
    amq.rooms.dismissError()
    open()
    browser.load(categories[categoryTabs.currentIndex])
  }

  function showForSelection() {
    selecting = true
    chosen = {}
    open()
    browser.load(categories[categoryTabs.currentIndex])
  }

  function pick(quizId) {
    if (selecting) {
      quizSelected(quizId, browser.quiz(quizId).name)
      close()
      return
    }
    chosen = browser.quiz(quizId)
    form.reset()
    amq.rooms.dismissError()
  }

  function submit() {
    form.showErrors(amq.rooms.hostCustomQuiz(form.collect(), chosen.name))
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: Math.round((parent.width - width) / 2)
  y: Math.round(Theme.safeTop + (parent.height - Theme.safeTop - Theme.safeBottom - height) / 2)
  width: Math.min(520, Overlay.overlay ? Overlay.overlay.width - 2 * Theme.space3 : 520)
  height: Overlay.overlay ? (Overlay.overlay.height - Theme.safeTop - Theme.safeBottom) - 2 * Theme.space3 : 640
  padding: 0
  closePolicy: Popup.CloseOnEscape

  Overlay.modal: Rectangle { color: Theme.overlay }

  enter: Transition {
    NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationFast }
  }

  background: RuSurface {
    radius: Theme.radiusLarge
    shadowSize: Theme.shadowLarge
  }

  Connections {
    target: dialog.amq.lobby

    function onEntered() {
      if (!dialog.selecting)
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

      RuButton {
        visible: !dialog.choosing
        iconOnly: true
        iconName: "chevron-left"
        variant: "ghost"
        accessibleName: qsTr("Back to the quizzes")
        onClicked: dialog.chosen = {}
      }
      RuText {
        text: qsTr("Custom quiz")
        kind: "title"
        Layout.fillWidth: true
      }
    }
    RuNotice {
      visible: !dialog.choosing && dialog.amq.rooms.error.length > 0
      kind: "danger"
      title: qsTr("The room didn't open")
      text: dialog.amq.rooms.error
      Layout.fillWidth: true
      Layout.leftMargin: Theme.space4
      Layout.rightMargin: Theme.space4
    }

    StackLayout {
      currentIndex: dialog.choosing ? 0 : 1
      Layout.fillWidth: true
      Layout.fillHeight: true

      ColumnLayout {
        spacing: Theme.space2

        RuTabs {
          id: categoryTabs
          model: dialog.categoryNames
          Layout.fillWidth: true
          Layout.leftMargin: Theme.space4
          Layout.rightMargin: Theme.space4
          onCurrentIndexChanged: dialog.browser.load(dialog.categories[currentIndex])
        }
        RuField {
          label: qsTr("Search quizzes")
          labelVisible: false
          leadingIcon: "search"
          placeholderText: qsTr("Name or creator")
          Layout.fillWidth: true
          Layout.leftMargin: Theme.space4
          Layout.rightMargin: Theme.space4
          onDisplayTextChanged: dialog.browser.searchText = displayText
        }
        ListView {
          id: list
          clip: true
          model: dialog.browser.quizzes
          boundsBehavior: Flickable.StopAtBounds
          Layout.fillWidth: true
          Layout.fillHeight: true
          Layout.leftMargin: Theme.space3
          Layout.rightMargin: Theme.space3
          ScrollBar.vertical: ScrollBar {}

          delegate: CustomQuizRow {
            width: ListView.view.width - Theme.space2
            onPicked: dialog.pick(quizId)
          }

          ColumnLayout {
            anchors.centerIn: parent
            width: parent.width - 2 * Theme.space4
            visible: list.count === 0
            spacing: Theme.space2

            RuKira {
              visible: dialog.browser.loading
              spinning: visible
              size: 24
              Layout.alignment: Qt.AlignHCenter
            }
            RuText {
              text: dialog.browser.loading ? qsTr("Loading…")
                  : dialog.browser.error.length > 0 ? dialog.browser.error : qsTr("No quizzes.")
              kind: "note"
              horizontalAlignment: Text.AlignHCenter
              Layout.fillWidth: true
            }
          }
        }
      }

      RuFlickable {
        contentWidth: width
        contentHeight: form.implicitHeight + 2 * Theme.space4
        ScrollBar.vertical: ScrollBar {}

        CustomQuizHostForm {
          id: form
          quiz: dialog.chosen
          x: Theme.space4
          y: Theme.space2
          width: parent.width - 2 * Theme.space4 - Theme.space3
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

      Item {
        Layout.fillWidth: true
      }
      RuButton {
        text: qsTr("Cancel")
        variant: "ghost"
        onClicked: dialog.close()
      }
      RuButton {
        visible: !dialog.choosing
        text: dialog.busy ? qsTr("Opening…") : qsTr("Open the room")
        variant: "primary"
        iconName: "plus"
        busy: dialog.busy
        enabled: !dialog.busy
        onClicked: dialog.submit()
      }
    }
  }
}
