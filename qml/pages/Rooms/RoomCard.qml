import QtQuick
import QtQuick.Layouts
import Amq

// One open room: the host's avatar, what the room is, who is in, and the two ways in. Its height follows its content,
// so nothing spills out at any window size or text scale. Colors always come with a word.
RuSurface {
  id: card

  required property int roomId
  required property string name
  required property string host
  required property url hostAvatarUrl
  required property string mode
  required property int playerCount
  required property int capacity
  required property int spectatorCount
  required property int songCount
  required property int songsLeft
  required property string guessTime
  required property bool isPrivate
  required property bool inLobby
  required property bool canJoin
  required property string friends
  required property int friendCount
  required property string kinds
  required property string difficulty
  required property int teamSize
  required property bool midGameJoin

  property bool busy: false

  signal joinRequested
  signal watchRequested
  signal detailsRequested

  readonly property var modeNames: ({
    standard: qsTr("Standard"),
    community: qsTr("Community"),
    royale: qsTr("Battle royale"),
    hint: qsTr("Hint"),
    lives: qsTr("Last man standing"),
    speed: qsTr("Quick draw"),
    boss: qsTr("Boss fight"),
    awards: qsTr("AMQ Awards")
  })

  implicitHeight: body.implicitHeight + 2 * Theme.space3
  Accessible.role: Accessible.Grouping
  Accessible.name: name

  ColumnLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space3
    spacing: Theme.space2

    RowLayout {
      spacing: Theme.space3
      Layout.fillWidth: true

      RuAvatar {
        name: card.host
        source: card.hostAvatarUrl
        size: 44
        Layout.alignment: Qt.AlignTop
      }
      ColumnLayout {
        spacing: 0
        Layout.fillWidth: true

        RuText {
          text: card.name
          kind: "heading"
          elide: Text.ElideRight
          maximumLineCount: 1
          Layout.fillWidth: true
        }
        RuText {
          text: qsTr("Hosted by %1").arg(card.host)
          kind: "meta"
          elide: Text.ElideRight
          maximumLineCount: 1
          Layout.fillWidth: true
        }
      }
      RuChip {
        visible: card.isPrivate
        text: qsTr("Private")
        iconName: "alert"
        Layout.alignment: Qt.AlignTop
      }
    }

    Flow {
      spacing: Theme.space1 + 2
      Layout.fillWidth: true
      Layout.preferredHeight: childrenRect.height

      RuChip {
        text: card.modeNames[card.mode]
      }
      RuChip {
        text: qsTr("%1/%2 players").arg(card.playerCount).arg(card.capacity)
      }
      RuChip {
        visible: card.spectatorCount > 0
        text: qsTr("%1 watching").arg(card.spectatorCount)
      }
      RuChip {
        text: qsTr("%1 songs, %2 s").arg(card.songCount).arg(card.guessTime)
      }
      RuChip {
        visible: card.kinds.length > 0
        text: card.kinds
      }
      RuChip {
        visible: card.difficulty.length > 0
        text: card.difficulty
      }
      RuChip {
        visible: card.midGameJoin && !card.inLobby
        text: qsTr("Join mid-game")
        iconName: "play"
      }
      RuChip {
        visible: card.teamSize > 1
        text: qsTr("Teams of %1").arg(card.teamSize)
        iconName: "users"
      }
    }

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      Rectangle {
        width: 10
        height: 10
        radius: 5
        color: card.inLobby ? Theme.success : Theme.warning
        border.width: 1
        border.color: Theme.ink
      }
      RuText {
        text: card.inLobby ? (card.canJoin ? qsTr("In lobby, open") : qsTr("In lobby, full"))
                           : qsTr("Playing, %1 songs left").arg(card.songsLeft)
        kind: "label"
        color: card.inLobby ? Theme.success : Theme.warning
        Layout.fillWidth: true
      }
    }
    RowLayout {
      visible: card.friendCount > 0
      spacing: Theme.space1
      Layout.fillWidth: true

      RuIcon {
        name: "heart"
        size: 14
        color: Theme.textSoft
      }
      RuText {
        text: card.friends
        kind: "meta"
        color: Theme.textSoft
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
      }
    }

    Item {
      Layout.fillHeight: true
    }
    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuButton {
        text: qsTr("Join")
        variant: "secondary"
        enabled: card.canJoin && !card.busy
        onClicked: card.joinRequested()
      }
      RuButton {
        text: qsTr("Watch")
        variant: "ghost"
        enabled: !card.busy
        onClicked: card.watchRequested()
      }
      Item {
        Layout.fillWidth: true
      }
      RuButton {
        iconOnly: true
        iconName: "info"
        variant: "ghost"
        accessibleName: qsTr("Room settings")
        onClicked: card.detailsRequested()
      }
    }
  }
}
