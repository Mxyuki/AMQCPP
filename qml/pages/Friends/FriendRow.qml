import QtQuick
import QtQuick.Layouts
import Amq

// One friend: avatar (tap for their profile), what they are doing (a dot plus a word), the room they are in,
// and the actions that make sense right now.
Item {
  id: row

  required property string name
  required property bool online
  required property string presence
  required property url avatarUrl
  required property bool canJoin
  required property string mode
  required property string roomName
  required property bool roomIsPrivate
  required property bool roomIsOpen
  required property int unread

  property bool canInvite: false

  signal profileRequested
  signal joinRequested
  signal watchRequested
  signal inviteRequested
  signal chatRequested

  readonly property var lobbyTexts: ({
    ranked: qsTr("In a ranked lobby"),
    themed: qsTr("In a themed lobby"),
    daily: qsTr("In a Quiz of the Day lobby"),
    jam: qsTr("In a Jam lobby"),
    event: qsTr("In an event lobby"),
    "private": qsTr("In a private lobby")
  })
  readonly property var quizTexts: ({
    ranked: qsTr("Playing ranked"),
    themed: qsTr("Playing a themed quiz"),
    daily: qsTr("Playing the Quiz of the Day"),
    jam: qsTr("Playing a Jam quiz"),
    event: qsTr("Playing an event quiz"),
    "private": qsTr("Playing a private quiz")
  })
  readonly property var watchTexts: ({
    ranked: qsTr("Watching ranked"),
    themed: qsTr("Watching a themed quiz"),
    daily: qsTr("Quiz of the Day"),
    jam: qsTr("Watching a Jam quiz"),
    event: qsTr("Watching an event quiz"),
    "private": qsTr("Watching a private quiz")
  })
  readonly property var presenceTexts: ({
    offline: qsTr("Offline"),
    online: qsTr("Online"),
    away: qsTr("Away"),
    busy: qsTr("Do not disturb"),
    lobby: lobbyTexts[mode] || qsTr("In a lobby"),
    quiz: quizTexts[mode] || qsTr("Playing a quiz"),
    spectating: watchTexts[mode] || qsTr("Watching a quiz"),
    nexus: qsTr("In the Nexus")
  })
  readonly property color presenceColor: {
    switch (presence) {
    case "online": return Theme.success
    case "away": return Theme.warning
    case "busy": return Theme.danger
    case "offline": return Theme.textFaint
    default: return Theme.focus
    }
  }
  readonly property int actionSize: Theme.hitTarget - 8
  readonly property string placeText: roomName.length > 0
      ? (roomIsPrivate ? qsTr("%1 (private)").arg(roomName) : roomName) : ""

  implicitHeight: content.implicitHeight + 2 * Theme.space2
  opacity: online ? 1 : 0.7
  Accessible.role: Accessible.ListItem
  Accessible.name: qsTr("%1, %2").arg(name).arg(presenceTexts[presence])

  RowLayout {
    id: content
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.verticalCenter: parent.verticalCenter
    anchors.leftMargin: Theme.space2
    anchors.rightMargin: Theme.space2
    spacing: Theme.space2

    Item {
      implicitWidth: 44
      implicitHeight: 44
      activeFocusOnTab: true
      Accessible.role: Accessible.Button
      Accessible.name: qsTr("Open the profile of %1").arg(row.name)
      Accessible.onPressAction: row.profileRequested()
      Keys.onReturnPressed: row.profileRequested()
      Keys.onSpacePressed: row.profileRequested()

      RuAvatar {
        anchors.centerIn: parent
        name: row.name
        source: row.avatarUrl
        size: 40
      }
      Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: "transparent"
        border.width: 2
        border.color: Theme.focus
        visible: parent.activeFocus
      }
      MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: row.profileRequested()
      }
    }
    ColumnLayout {
      spacing: 0
      Layout.fillWidth: true

      RuText {
        text: row.name
        kind: "label"
        font.pixelSize: Theme.sizeMd
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      RowLayout {
        spacing: Theme.space1
        Layout.fillWidth: true

        Rectangle {
          width: 8
          height: 8
          radius: 4
          color: row.presenceColor
          border.width: 1
          border.color: Theme.ink
        }
        RuText {
          text: row.presenceTexts[row.presence]
          kind: "meta"
          color: row.online ? row.presenceColor : Theme.textFaint
          font.weight: Font.ExtraBold
          elide: Text.ElideRight
          maximumLineCount: 1
          Layout.fillWidth: true
        }
      }
      RuText {
        visible: row.placeText.length > 0
        text: row.placeText
        kind: "meta"
        color: Theme.textSoft
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
    }
    RuButton {
      visible: row.canJoin && row.roomIsOpen
      iconOnly: true
      iconName: "play"
      variant: "secondary"
      accessibleName: qsTr("Join %1").arg(row.name)
      implicitHeight: row.actionSize
      onClicked: row.joinRequested()
    }
    RuButton {
      visible: row.canJoin && !row.roomIsOpen
      iconOnly: true
      iconName: "tv"
      variant: "secondary"
      accessibleName: qsTr("Watch %1").arg(row.name)
      implicitHeight: row.actionSize
      onClicked: row.watchRequested()
    }
    RuButton {
      visible: row.canInvite && row.online
      iconOnly: true
      iconName: "plus"
      variant: "ghost"
      accessibleName: qsTr("Invite %1").arg(row.name)
      implicitHeight: row.actionSize
      onClicked: row.inviteRequested()
    }
    RuButton {
      visible: row.online || row.unread > 0
      iconOnly: true
      iconName: "chat"
      variant: row.unread > 0 ? "secondary" : "ghost"
      accessibleName: qsTr("Message %1").arg(row.name)
      implicitHeight: row.actionSize
      onClicked: row.chatRequested()

      ChatPing {
        visible: row.unread > 0
        x: parent.width - width * 0.7
        y: -height * 0.3
        text: row.unread > 99 ? "99+" : String(row.unread)
        Accessible.name: qsTr("%n unread message(s)", "", row.unread)
      }
    }
  }

  Rectangle {
    anchors.bottom: parent.bottom
    anchors.left: parent.left
    anchors.right: parent.right
    anchors.leftMargin: Theme.space3
    height: 1
    color: Theme.line
  }
}
