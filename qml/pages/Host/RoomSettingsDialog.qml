import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Opens a room, or changes the settings of the room you host. The form scrolls; the buttons stay in view.
Popup {
  id: dialog

  required property AmqController amq

  // "host" opens a new room, "edit" changes the settings of the current one.
  property string mode: "host"

  readonly property bool hosting: mode === "host"
  readonly property bool busy: hosting && amq.rooms.joining

  function show(newMode) {
    mode = newMode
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

  function submit() {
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
        }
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
      contentWidth: width
      contentHeight: form.implicitHeight + 2 * Theme.space4
      Layout.fillWidth: true
      Layout.fillHeight: true
      ScrollBar.vertical: ScrollBar {}

      RoomSettingsForm {
        id: form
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
