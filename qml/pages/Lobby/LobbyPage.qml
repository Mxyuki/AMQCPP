import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// The room you are in: everyone in it, the way to get the game going, and the chat. On a phone the players get the
// whole screen and the chat comes up on demand.
Item {
  id: page

  required property AmqController amq

  readonly property var lobby: amq.lobby
  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space3 : Theme.space5
  readonly property int cellWidth: compact ? 88 : 116
  readonly property int columns: Math.max(1, Math.floor((grid.width + Theme.space2) / (cellWidth + Theme.space2)))
  readonly property int chatWidth: 340
  readonly property bool chatShown: !compact || chatSheet.open

  signal profileRequested(string name)
  signal settingsRequested

  RowLayout {
    anchors.fill: parent
    anchors.margins: page.gutter
    spacing: Theme.space4

    ColumnLayout {
      spacing: Theme.space3
      Layout.fillWidth: true
      Layout.fillHeight: true

      RowLayout {
        spacing: Theme.space3
        Layout.fillWidth: true

        ColumnLayout {
          spacing: 0
          Layout.fillWidth: true

          RuText {
            text: page.lobby.roomName
            kind: "title"
            font.pixelSize: page.compact ? Theme.sizeLg : Theme.sizeXl
            elide: Text.ElideRight
            maximumLineCount: 1
            Layout.fillWidth: true
          }
          RuText {
            text: page.lobby.started ? qsTr("Game started · %1 players").arg(page.lobby.playerCount)
                : page.lobby.daily ? qsTr("%n player(s)", "", page.lobby.playerCount)
                : qsTr("%1/%2 players · %3 ready · host %4").arg(page.lobby.playerCount).arg(page.lobby.capacity)
                    .arg(page.lobby.readyCount).arg(page.lobby.hostName)
            kind: "meta"
            elide: Text.ElideRight
            maximumLineCount: 1
            Layout.fillWidth: true
          }
          RowLayout {
            visible: page.lobby.communityMode
            spacing: Theme.space1
            Layout.fillWidth: true

            RuIcon {
              name: "book"
              size: 12
              color: Theme.textSoft
            }
            RuText {
              text: page.lobby.customQuizName.length > 0 ? page.lobby.customQuizName : qsTr("No quiz picked")
              kind: "meta"
              font.weight: Font.ExtraBold
              elide: Text.ElideRight
              maximumLineCount: 1
              Layout.fillWidth: true
            }
          }
          RowLayout {
            visible: page.lobby.selfTeam > 0
            spacing: Theme.space1
            Layout.fillWidth: true

            Rectangle {
              width: 12
              height: 12
              radius: 3
              color: page.lobby.selfTeamColor
              border.width: 1
              border.color: Theme.ink
            }
            RuText {
              text: qsTr("You are in team %1").arg(page.lobby.selfTeam)
              kind: "meta"
              font.weight: Font.ExtraBold
              color: Theme.readable(page.lobby.selfTeamColor)
              Layout.fillWidth: true
            }
          }
        }
        RuButton {
          visible: page.lobby.isHost && !page.lobby.started
          iconOnly: true
          iconName: "settings"
          accessibleName: qsTr("Room settings")
          onClicked: page.settingsRequested()
        }
        RuButton {
          text: qsTr("Leave")
          iconName: "logout"
          onClicked: page.lobby.leave()
        }
      }

      RuNotice {
        visible: page.lobby.pinged
        kind: "warning"
        title: qsTr("The host is waiting for you")
        text: qsTr("Press ready.")
        Layout.fillWidth: true

        RuButton {
          text: qsTr("I'm ready")
          variant: "secondary"
          onClicked: page.lobby.toggleReady()
        }
        RuButton {
          text: qsTr("Dismiss")
          variant: "ghost"
          onClicked: page.lobby.dismissPing()
        }
      }

      RuNotice {
        visible: page.lobby.started
        kind: "info"
        title: qsTr("The game has started")
        text: qsTr("Quiz not built yet.")
        Layout.fillWidth: true
      }

      ThemedTeamPanel {
        visible: page.lobby.themed && !page.lobby.isSpectator
        amq: page.amq
        Layout.fillWidth: true
        Layout.rightMargin: Theme.shadow
      }

      Item {
        Layout.fillWidth: true
        Layout.fillHeight: true

        RuFlickable {
          anchors.fill: parent
          contentWidth: width
          contentHeight: grid.implicitHeight + Theme.space3
          ScrollBar.vertical: ScrollBar {}

          GridLayout {
            id: grid
            width: parent.width - Theme.space2
            columns: page.columns
            columnSpacing: Theme.space2
            rowSpacing: Theme.space2
            uniformCellWidths: true

            Repeater {
              model: page.lobby.players

              delegate: PlayerTile {
                avatarSize: page.compact ? 52 : 64
                showReady: !page.lobby.started && !page.lobby.daily
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                onClicked: {
                  if (page.lobby.isHost && !isSelf)
                    actions.show(name)
                  else
                    page.profileRequested(name)
                }
              }
            }
          }
        }
        RuText {
          anchors.centerIn: parent
          visible: page.lobby.playerCount === 0
          text: qsTr("Nobody is playing yet.")
          kind: "note"
        }
      }

      SpectatorList {
        amq: page.amq
        expanded: !page.compact
        Layout.fillWidth: true
        onProfileRequested: name => page.profileRequested(name)
      }
      LobbyActions {
        amq: page.amq
        showChatButton: page.compact
        Layout.fillWidth: true
        onChatRequested: chatSheet.open = true
      }
    }

    RuSurface {
      visible: !page.compact
      Layout.preferredWidth: page.chatWidth
      Layout.fillHeight: true
      Layout.rightMargin: Theme.shadow
      Layout.bottomMargin: Theme.shadow

      ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.space3
        spacing: Theme.space2

        RuText {
          text: qsTr("Chat")
          kind: "title"
          Layout.fillWidth: true
        }
        ChatView {
          amq: page.amq
          Layout.fillWidth: true
          Layout.fillHeight: true
        }
      }
    }
  }

  PlayerActions {
    id: actions
    amq: page.amq
    onProfileRequested: name => page.profileRequested(name)
  }

  ChatSheet {
    id: chatSheet
    amq: page.amq
    anchors.fill: parent
  }
}
