import QtQuick
import QtQuick.Layouts
import Amq

// Pick a socket command from the list, fill in its fields, send it.
RuSurface {
  id: sender

  required property AmqController amq

  readonly property var selected: picker.currentItem
  property bool justSent: false

  implicitHeight: content.implicitHeight + 2 * Theme.space5

  function send() {
    const errors = sender.amq.sendCommand(selected.type, selected.command, form.values())
    form.showErrors(errors)
    justSent = Object.keys(errors).length === 0
    if (justSent)
      confirmation.restart()
  }

  ColumnLayout {
    id: content
    anchors.fill: parent
    anchors.margins: Theme.space5
    spacing: Theme.space4

    RuText {
      text: qsTr("Send a command")
      kind: "title"
      Layout.fillWidth: true
    }
    RuNotice {
      kind: "warning"
      title: qsTr("This is your real account")
      text: qsTr("Runs on the live server.")
      Layout.fillWidth: true
    }

    RuSelect {
      id: picker
      label: qsTr("Command")
      placeholderText: qsTr("Search %1 commands").arg(sender.amq.commands.length)
      emptyText: sender.amq.commands.length === 0 ? qsTr("Commands not loaded.")
                                                    : qsTr("No match.")
      model: sender.amq.commands
      textRole: "command"
      tagRole: "type"
      Layout.fillWidth: true
      onActivated: sender.justSent = false
    }

    RuText {
      visible: sender.selected === null
      kind: "note"
      text: qsTr("Pick a command.")
      Layout.fillWidth: true
    }
    CommandForm {
      id: form
      command: sender.selected
      Layout.fillWidth: true
    }

    RowLayout {
      spacing: Theme.space3
      Layout.fillWidth: true

      RuButton {
        text: qsTr("Send command")
        variant: "primary"
        iconName: "play"
        enabled: sender.selected !== null && sender.amq.connected
        onClicked: sender.send()
      }
      RowLayout {
        visible: sender.justSent
        spacing: Theme.space1

        RuIcon {
          name: "check"
          color: Theme.success
        }
        RuText {
          text: qsTr("Sent.")
          kind: "meta"
          color: Theme.success
          font.weight: Font.ExtraBold
        }
      }
    }
  }

  Timer {
    id: confirmation
    interval: 5000
    onTriggered: sender.justSent = false
  }
}
