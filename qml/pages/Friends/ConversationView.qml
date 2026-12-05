import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// A direct conversation with one friend: their name on top, the messages, and the input at the bottom.
ColumnLayout {
  id: conversation

  required property AmqController amq

  readonly property var messages: amq.messages

  signal profileRequested(string friendName)

  function send() {
    Qt.inputMethod.commit()
    messages.send(input.text)
    input.text = ""
  }

  spacing: Theme.space3

  RowLayout {
    spacing: Theme.space2
    Layout.fillWidth: true

    RuButton {
      iconOnly: true
      iconName: "chevron-left"
      variant: "ghost"
      accessibleName: qsTr("Back to friends")
      onClicked: conversation.messages.close()
    }
    RuAvatar {
      name: conversation.messages.partner
      source: conversation.messages.partnerAvatarUrl
      size: 36

      MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: conversation.profileRequested(conversation.messages.partner)
      }
    }
    ColumnLayout {
      spacing: 0
      Layout.fillWidth: true

      RuText {
        text: conversation.messages.partner
        kind: "label"
        font.pixelSize: Theme.sizeMd
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      RuText {
        text: conversation.messages.partnerOnline ? qsTr("Online") : qsTr("Offline")
        kind: "meta"
        color: conversation.messages.partnerOnline ? Theme.success : Theme.textFaint
        Layout.fillWidth: true
      }
    }
  }

  ListView {
    id: lines
    clip: true
    model: conversation.messages.conversation
    spacing: Theme.space2
    Layout.fillWidth: true
    Layout.fillHeight: true
    ScrollBar.vertical: ScrollBar {}
    onCountChanged: Qt.callLater(positionViewAtEnd)
    onHeightChanged: Qt.callLater(positionViewAtEnd)

    delegate: MessageBubble {
      width: ListView.view.width
    }

    RuText {
      anchors.centerIn: parent
      visible: lines.count === 0
      text: qsTr("Say hi!")
      kind: "note"
    }
  }

  RowLayout {
    spacing: Theme.space2
    Layout.fillWidth: true

    RuField {
      id: input
      label: qsTr("Message")
      labelVisible: false
      placeholderText: conversation.messages.partnerOnline ? qsTr("Message") : qsTr("Offline")
      enabled: conversation.messages.partnerOnline
      maximumLength: 92
      Layout.fillWidth: true
      onAccepted: conversation.send()
    }
    RuButton {
      text: qsTr("Send")
      variant: "secondary"
      enabled: input.enabled && input.displayText.trim().length > 0
      onClicked: conversation.send()
    }
  }
}
