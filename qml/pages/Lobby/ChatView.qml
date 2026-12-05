import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// The room chat: messages on top, the input at the bottom. Joins and leaves appear as short notes.
ColumnLayout {
  id: chat

  required property AmqController amq

  function escaped(text) {
    return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
  }

  function senderColor(line) {
    if (line.isTeam && line.senderColor.length > 0)
      return Theme.readable(line.senderColor)
    return line.isOwn ? Theme.textSoft : Theme.focus
  }

  function send() {
    chat.amq.lobby.sendChat(input.text)
    input.text = ""
  }

  spacing: Theme.space2

  ListView {
    id: messages
    clip: true
    model: chat.amq.lobby.chat
    spacing: Theme.space1
    Layout.fillWidth: true
    Layout.fillHeight: true
    ScrollBar.vertical: ScrollBar {}
    onCountChanged: Qt.callLater(positionViewAtEnd)
    onHeightChanged: Qt.callLater(positionViewAtEnd)

    delegate: Item {
      id: line

      required property string sender
      required property string text
      required property bool isSystem
      required property bool isOwn
      required property bool isTeam
      required property string senderColor

      width: ListView.view.width - Theme.space3
      implicitHeight: label.implicitHeight + Theme.space1
      height: implicitHeight

      RuText {
        id: label
        width: parent.width
        textFormat: Text.StyledText
        text: line.isSystem ? "<i>" + chat.escaped(line.text) + "</i>"
                            : "<font color=\"" + chat.senderColor(line) + "\"><b>"
                              + chat.escaped(line.isOwn ? qsTr("You") : line.sender) + "</b>"
                              + (line.isTeam ? " " + qsTr("(team)") : "") + ":</font> " + chat.escaped(line.text)
        kind: line.isSystem ? "meta" : "body"
        font.pixelSize: Theme.sizeSm
        color: line.isSystem ? Theme.textFaint : (line.isOwn ? Theme.textSoft : Theme.textMain)
        horizontalAlignment: line.isSystem ? Text.AlignHCenter : Text.AlignLeft
        wrapMode: Text.Wrap
      }
    }

    RuText {
      anchors.centerIn: parent
      visible: messages.count === 0
      text: qsTr("No messages yet. Say hi!")
      kind: "note"
    }
  }

  RuCheck {
    visible: chat.amq.lobby.selfTeam > 0
    text: qsTr("Team only")
    checked: chat.amq.lobby.teamChat
    onToggled: chat.amq.lobby.teamChat = checked
    Layout.fillWidth: true
  }
  RowLayout {
    spacing: Theme.space2
    Layout.fillWidth: true

    RuField {
      id: input
      label: qsTr("Message")
      labelVisible: false
      placeholderText: qsTr("Message")
      maximumLength: 150
      Layout.fillWidth: true
      onAccepted: chat.send()
    }
    RuButton {
      text: qsTr("Send")
      variant: "secondary"
      enabled: input.text.trim().length > 0
      onClicked: chat.send()
    }
  }
}
