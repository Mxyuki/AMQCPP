import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// The friend list, reachable from every page: join a friend's game, invite friends to the room you are in, or
// talk to one of them.
Rectangle {
  id: panel

  required property AmqController amq

  readonly property var friends: amq.friends
  readonly property var list: amq.friends.list

  signal closeRequested
  signal joinRequested(int roomId, string roomName, bool isPrivate, bool watch)
  signal profileRequested(string friendName)

  color: Theme.milk

  Rectangle {
    width: Theme.outline
    height: parent.height
    color: Theme.ink
  }

  ConversationView {
    visible: panel.amq.messages.partner.length > 0
    amq: panel.amq
    anchors.fill: parent
    anchors.leftMargin: Theme.space4 + Theme.outline
    anchors.rightMargin: Theme.space4
    anchors.topMargin: Theme.space4
    anchors.bottomMargin: Theme.space2
    onProfileRequested: friendName => panel.profileRequested(friendName)
  }

  ColumnLayout {
    visible: panel.amq.messages.partner.length === 0
    anchors.fill: parent
    anchors.leftMargin: Theme.space4 + Theme.outline
    anchors.rightMargin: Theme.space4
    anchors.topMargin: Theme.space4
    anchors.bottomMargin: Theme.space2
    spacing: Theme.space3

    RowLayout {
      Layout.fillWidth: true

      ColumnLayout {
        spacing: 0
        Layout.fillWidth: true

        RuText {
          text: qsTr("Friends")
          kind: "title"
          Layout.fillWidth: true
        }
        RuText {
          text: qsTr("%1 of %2 online").arg(panel.friends.onlineCount).arg(panel.friends.totalCount)
          kind: "note"
          Layout.fillWidth: true
        }
      }
      RuButton {
        text: qsTr("Close")
        variant: "ghost"
        iconName: "close"
        onClicked: panel.closeRequested()
      }
    }

    RuNotice {
      visible: panel.amq.rooms.inRoom
      kind: "info"
      title: qsTr("Invite from here")
      text: qsTr("Invite friends to %1.").arg(panel.amq.rooms.currentRoomName)
      Layout.fillWidth: true
    }

    RuField {
      label: qsTr("Find a friend")
      placeholderText: qsTr("Name")
      Layout.fillWidth: true
      onTextChanged: panel.list.searchText = text
    }

    ListView {
      id: view
      clip: true
      model: panel.list
      Layout.fillWidth: true
      Layout.fillHeight: true
      ScrollBar.vertical: ScrollBar {}

      delegate: FriendRow {
        required property int roomId

        readonly property string placeName: roomName.length > 0 ? roomName : qsTr("%1's room").arg(name)

        width: ListView.view.width
        canInvite: panel.amq.rooms.inRoom
        onProfileRequested: panel.profileRequested(name)
        onJoinRequested: panel.joinRequested(roomId, placeName, roomIsPrivate, false)
        onWatchRequested: panel.joinRequested(roomId, placeName, roomIsPrivate, true)
        onInviteRequested: panel.friends.invite(name)
        onChatRequested: panel.amq.messages.open(name)
      }

      ColumnLayout {
        anchors.centerIn: parent
        visible: view.count === 0
        spacing: Theme.space2
        width: Math.min(parent.width, 260)

        RuText {
          text: panel.friends.totalCount === 0 ? qsTr("No friends yet") : qsTr("No friend matches")
          kind: "heading"
          Layout.alignment: Qt.AlignHCenter
        }
        RuText {
          text: panel.friends.totalCount === 0
              ? qsTr("No friends yet.")
              : qsTr("Check the name.")
          kind: "note"
          horizontalAlignment: Text.AlignHCenter
          Layout.fillWidth: true
        }
      }
    }
  }
}
