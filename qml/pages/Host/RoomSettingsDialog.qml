import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Opens a room, or changes the settings of the room you host, which can also switch between a standard quiz and a
// community quiz. The form scrolls; the buttons stay in view.
Popup {
  id: dialog

  required property AmqController amq

  // "host" opens a new room, "edit" changes the settings of the current one.
  property string mode: "host"

  readonly property bool hosting: mode === "host"
  readonly property bool busy: hosting && amq.rooms.joining
  readonly property bool community: !hosting && quizModeTabs.currentIndex === 1
  property int pickedQuizId: 0
  property string pickedQuizName

  function show(newMode) {
    mode = newMode
    pickedQuizId = 0
    pickedQuizName = ""
    quizModeTabs.currentIndex = !hosting && amq.lobby.communityMode ? 1 : 0
    form.editing = !hosting
    form.apply(hosting ? amq.presets.lastUsed() : amq.lobby.settingsForm())
    amq.rooms.dismissError()
    open()
  }

  // Presets keep no password: the one already typed stays.
  function loadPreset(name) {
    const loaded = amq.presets.load(name)
    loaded.password = form.collect().password
    form.apply(loaded)
  }

  // A code holds no name, privacy, password or mode: the form keeps its own.
  function loadCode(code) {
    const loaded = amq.presets.fromCode(code)
    if (!loaded.base) {
      presetsPopup.codeNote = qsTr("Not a settings code.")
      return
    }
    const current = form.collect()
    loaded.roomName = current.roomName
    loaded.isPrivate = current.isPrivate
    loaded.password = current.password
    loaded.solo = current.solo
    form.apply(loaded)
    presetsPopup.close()
  }

  function copyCode() {
    const code = amq.presets.code(form.collect())
    if (code.length === 0) {
      presetsPopup.codeNote = qsTr("No code for these settings.")
      return
    }
    amq.copyText(code)
    presetsPopup.codeNote = qsTr("Code copied.")
  }

  function submit() {
    if (community) {
      amq.lobby.useCommunityQuiz(pickedQuizId)
      close()
      return
    }
    const values = form.collect()
    const errors = hosting ? amq.rooms.host(values) : amq.lobby.changeSettings(values)
    form.showErrors(errors)
    if (Object.keys(errors).length === 0 && !hosting)
      close()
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

  CustomQuizDialog {
    id: quizPicker
    amq: dialog.amq
    onQuizSelected: (quizId, name) => {
      dialog.pickedQuizId = quizId
      dialog.pickedQuizName = name
    }
  }

  Connections {
    target: dialog.amq.lobby

    function onEntered() {
      if (dialog.hosting)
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
        text: dialog.hosting ? qsTr("Host a room") : qsTr("Room settings")
        kind: "title"
        Layout.fillWidth: true
      }
      RuButton {
        visible: !dialog.community
        text: qsTr("Presets")
        iconName: "folder"
        onClicked: presetsPopup.toggle()

        PresetsPopup {
          id: presetsPopup
          presets: dialog.amq.presets
          y: parent.height + Theme.space2
          x: parent.width - width
          onSaveRequested: name => dialog.amq.presets.save(name, form.collect())
          onLoadRequested: name => dialog.loadPreset(name)
          onCodeLoadRequested: code => dialog.loadCode(code)
          onCodeCopyRequested: dialog.copyCode()
        }
      }
    }
    RuTabs {
      id: quizModeTabs
      visible: !dialog.hosting
      model: [qsTr("Standard quiz"), qsTr("Community quiz")]
      Layout.fillWidth: true
      Layout.leftMargin: Theme.space4
      Layout.rightMargin: Theme.space4
    }
    ColumnLayout {
      visible: dialog.community
      spacing: Theme.space3
      Layout.fillWidth: true
      Layout.fillHeight: true
      Layout.margins: Theme.space4

      RuText {
        text: qsTr("Quiz")
        kind: "field"
        Layout.fillWidth: true
      }
      RuText {
        text: dialog.pickedQuizName.length > 0 ? dialog.pickedQuizName
            : dialog.amq.lobby.customQuizName.length > 0 ? dialog.amq.lobby.customQuizName : qsTr("No quiz picked")
        kind: "body"
        font.weight: Font.ExtraBold
        wrapMode: Text.Wrap
        Layout.fillWidth: true
      }
      RuButton {
        text: qsTr("Pick a quiz")
        iconName: "book"
        onClicked: quizPicker.showForSelection()
      }
      Item {
        Layout.fillHeight: true
      }
    }
    RuNotice {
      visible: dialog.hosting && dialog.amq.rooms.error.length > 0
      kind: "danger"
      title: qsTr("The room didn't open")
      text: dialog.amq.rooms.error
      Layout.fillWidth: true
      Layout.leftMargin: Theme.space4
      Layout.rightMargin: Theme.space4
    }
    RuFlickable {
      visible: !dialog.community
      contentWidth: width
      contentHeight: form.implicitHeight + 2 * Theme.space4
      Layout.fillWidth: true
      Layout.fillHeight: true
      ScrollBar.vertical: ScrollBar {}

      RoomSettingsForm {
        id: form
        rooms: dialog.amq.rooms
        x: Theme.space4
        y: Theme.space2
        width: parent.width - 2 * Theme.space4 - Theme.space3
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
        text: dialog.hosting ? (dialog.busy ? qsTr("Opening…") : qsTr("Open the room")) : qsTr("Save changes")
        variant: "primary"
        iconName: dialog.hosting ? "plus" : "check"
        busy: dialog.busy
        enabled: !dialog.busy
        onClicked: dialog.submit()
      }
    }
  }
}
