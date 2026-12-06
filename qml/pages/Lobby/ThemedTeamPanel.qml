import QtQuick
import QtQuick.Layouts
import Amq

// The small team a themed quiz is played in: make one, join a friend's with its code or a random public one; once
// in, its code to share, its members, and for its host the public switch and kicks.
RuSurface {
  id: panel

  required property AmqController amq

  readonly property var lobby: amq.lobby

  implicitHeight: body.implicitHeight + 2 * Theme.space3

  ColumnLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space3
    spacing: Theme.space2

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuText {
        text: qsTr("Team")
        kind: "heading"
        Layout.fillWidth: true
      }
      RuText {
        visible: panel.lobby.hasThemedTeam
        text: qsTr("%1/%2").arg(panel.lobby.themedTeamMembers.length).arg(panel.lobby.themedTeamSize)
        kind: "meta"
      }
    }

    RowLayout {
      visible: !panel.lobby.hasThemedTeam
      spacing: Theme.space2
      Layout.fillWidth: true

      RuField {
        id: codeField
        label: qsTr("Team code")
        labelVisible: false
        placeholderText: qsTr("Code")
        maximumLength: 5
        inputMethodHints: Qt.ImhNoPredictiveText
        Layout.fillWidth: true
        onAccepted: joinButton.clicked()
      }
      RuButton {
        id: joinButton
        text: qsTr("Join")
        enabled: codeField.displayText.trim().length === 5
        onClicked: {
          panel.lobby.joinThemedTeam(codeField.displayText)
          codeField.text = ""
        }
      }
    }
    Flow {
      visible: !panel.lobby.hasThemedTeam
      spacing: Theme.space2
      Layout.fillWidth: true

      RuButton {
        text: qsTr("New team")
        iconName: "plus"
        variant: "primary"
        onClicked: panel.lobby.createThemedTeam()
      }
      RuButton {
        text: qsTr("Random team")
        iconName: "users"
        onClicked: panel.lobby.joinPublicThemedTeam()
      }
    }

    RowLayout {
      visible: panel.lobby.hasThemedTeam
      spacing: Theme.space2
      Layout.fillWidth: true

      RuText {
        text: panel.lobby.themedTeamCode
        kind: "title"
        font.family: Theme.fontFile
        Layout.fillWidth: true
      }
      RuButton {
        iconName: "link"
        iconOnly: true
        accessibleName: qsTr("Copy code")
        onClicked: panel.amq.copyText(panel.lobby.themedTeamCode)
      }
      RuButton {
        text: panel.lobby.themedTeamPublic ? qsTr("Public") : qsTr("Private")
        enabled: panel.lobby.themedTeamHost
        onClicked: panel.lobby.toggleThemedTeamPublic()
      }
    }
    Flow {
      visible: panel.lobby.hasThemedTeam
      spacing: Theme.space2
      Layout.fillWidth: true

      Repeater {
        model: panel.lobby.themedTeamMembers

        delegate: ThemedTeamMember {
          required property string modelData
          name: modelData
          kickable: panel.lobby.themedTeamHost && modelData !== panel.amq.username
          onKickRequested: panel.lobby.kickFromThemedTeam(modelData)
        }
      }
    }
    RuButton {
      visible: panel.lobby.hasThemedTeam
      text: qsTr("Leave team")
      variant: "ghost"
      onClicked: panel.lobby.leaveThemedTeam()
    }
  }
}
