import QtQuick
import QtQuick.Layouts
import Amq

// The one thing to do next (ready up, start, join in) and the secondary choices. On a phone the chat button lives here
// too, with a ping showing how many messages came in while the chat was closed.
RowLayout {
  id: actions

  required property AmqController amq

  property bool showChatButton: false

  signal chatRequested

  readonly property var lobby: amq.lobby

  spacing: Theme.space2

  DailyCountdown {
    visible: actions.lobby.daily && !actions.lobby.started && !actions.lobby.isSpectator
             && !isNaN(actions.lobby.startsAt.getTime())
    target: actions.lobby.startsAt
    Layout.fillWidth: true
  }
  RuButton {
    visible: !actions.lobby.started && actions.lobby.isHost && !actions.lobby.daily
    text: qsTr("Start game")
    variant: "primary"
    iconName: "play"
    enabled: actions.lobby.canStart
    Layout.fillWidth: true
    onClicked: actions.lobby.waitingCount > 0 ? startAnyway.open() : actions.lobby.start()
  }
  RuButton {
    visible: !actions.lobby.started && !actions.lobby.isHost && actions.lobby.isSpectator
    text: qsTr("Join as player")
    variant: "primary"
    Layout.fillWidth: true
    onClicked: actions.lobby.play()
  }
  RuButton {
    visible: !actions.lobby.started && !actions.lobby.isHost && !actions.lobby.isSpectator && !actions.lobby.daily
    text: actions.lobby.isReady ? qsTr("Not ready") : qsTr("I'm ready")
    variant: "primary"
    iconName: actions.lobby.isReady ? "" : "check"
    Layout.fillWidth: true
    onClicked: actions.lobby.toggleReady()
  }
  // On a phone the row is shared with the team and chat buttons: Watch keeps only its icon.
  RuButton {
    visible: !actions.lobby.started && !actions.lobby.isSpectator && !actions.lobby.daily
    text: qsTr("Watch")
    iconName: actions.showChatButton ? "tv" : ""
    iconOnly: actions.showChatButton
    variant: "ghost"
    onClicked: actions.lobby.watch()
  }
  Item {
    visible: (actions.lobby.started || !actions.showChatButton) && !actions.lobby.daily
    Layout.fillWidth: !actions.showChatButton
  }

  Item {
    id: teamButton
    visible: !actions.lobby.started && !actions.lobby.isSpectator && actions.lobby.teamCount > 0
    implicitWidth: Theme.hitTarget + 8
    implicitHeight: Theme.hitTarget
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: actions.lobby.selfTeam > 0 ? qsTr("Team %1, change team").arg(actions.lobby.selfTeam)
                                                : qsTr("Pick a team")
    Keys.onReturnPressed: picker.toggle()
    Keys.onSpacePressed: picker.toggle()

    RuSurface {
      anchors.fill: parent
      anchors.rightMargin: Theme.shadowSmall
      anchors.bottomMargin: Theme.shadowSmall
      radius: Theme.radiusSmall
      shadowSize: Theme.shadowSmall
      fill: actions.lobby.selfTeam > 0 ? actions.lobby.selfTeamColor : Theme.paper

      RuText {
        anchors.centerIn: parent
        singleLine: true
        text: actions.lobby.selfTeam > 0 ? actions.lobby.selfTeam : qsTr("Team")
        kind: "title"
        font.pixelSize: actions.lobby.selfTeam > 0 ? Theme.sizeLg : Theme.sizeSm
        color: Theme.ink
        wrapMode: Text.NoWrap
      }
    }
    Rectangle {
      anchors.fill: parent
      anchors.margins: -3
      radius: Theme.radiusSmall + 3
      color: "transparent"
      border.width: 2
      border.color: Theme.focus
      visible: teamButton.activeFocus
    }
    MouseArea {
      anchors.fill: parent
      cursorShape: Qt.PointingHandCursor
      onClicked: picker.toggle()
    }
    TeamPicker {
      id: picker
      amq: actions.amq
      y: -height - Theme.space2
      x: 0
    }
  }

  RuDialog {
    id: startAnyway
    title: qsTr("Start without everyone?")
    text: qsTr("%n player(s) haven't pressed ready yet.", "", actions.lobby.waitingCount)
    keepText: qsTr("Wait for them")
    confirmText: qsTr("Start anyway")
    onConfirmed: actions.lobby.start()
  }

  ChatButton {
    visible: actions.showChatButton
    amq: actions.amq
    Layout.fillWidth: actions.lobby.started
    onClicked: actions.chatRequested()
  }
}
