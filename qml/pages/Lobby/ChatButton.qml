import QtQuick
import Amq

// Opens the chat on a phone. A ping shows how many messages arrived while it was closed, and a second one in the
// team's color counts the team messages among them.
RuButton {
  id: button

  required property AmqController amq

  readonly property int unread: amq.lobby.unread
  readonly property int unreadTeam: amq.lobby.unreadTeam

  function countText(count) {
    return count > 99 ? "99+" : String(count)
  }

  text: qsTr("Chat")
  iconName: "chat"
  variant: unread > 0 ? "secondary" : "default"

  Row {
    x: parent.width - width + allPing.width * 0.3
    y: -allPing.height * 0.3
    spacing: -Theme.space1
    layoutDirection: Qt.RightToLeft

    ChatPing {
      id: allPing
      visible: button.unread > 0
      text: button.countText(button.unread)
      fill: Theme.strawberry
      Accessible.name: qsTr("%n unread message(s)", "", button.unread)
    }
    ChatPing {
      visible: button.unreadTeam > 0
      text: button.countText(button.unreadTeam)
      fill: button.amq.lobby.selfTeamColor
      Accessible.name: qsTr("%n unread team message(s)", "", button.unreadTeam)
    }
  }
}
