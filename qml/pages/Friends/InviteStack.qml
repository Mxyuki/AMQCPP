import QtQuick
import QtQuick.Layouts
import Amq

// Game invitations from friends, bottom right. Each one stays until it is answered.
ColumnLayout {
  id: stack

  required property AmqController amq

  spacing: Theme.space3

  Repeater {
    model: stack.amq.friends.invites

    delegate: RuNotice {
      id: invite

      required property var modelData

      kind: "info"
      title: qsTr("%1 invited you to a room").arg(modelData.sender)
      text: qsTr("Room %1. Joins as spectator.").arg(modelData.gameId)
      Layout.fillWidth: true

      RuButton {
        text: qsTr("Join room")
        variant: "secondary"
        onClicked: {
          stack.amq.rooms.spectate(invite.modelData.gameId, "", true)
          stack.amq.friends.dismissInvite(invite.modelData.sender, invite.modelData.gameId)
        }
      }
      RuButton {
        text: qsTr("Dismiss")
        variant: "ghost"
        onClicked: stack.amq.friends.dismissInvite(invite.modelData.sender, invite.modelData.gameId)
      }
    }
  }
}
