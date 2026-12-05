import QtQuick
import QtQuick.Layouts
import Amq

// Who is signed in, and the way out.
RuSurface {
  id: account

  required property AmqController amq

  implicitHeight: body.implicitHeight + 2 * Theme.space5

  ColumnLayout {
    id: body
    anchors.fill: parent
    anchors.margins: Theme.space5
    spacing: Theme.space4

    RowLayout {
      spacing: Theme.space3
      Layout.fillWidth: true

      RuAvatar {
        name: account.amq.username
        source: account.amq.avatarUrl
        size: 64
      }
      ColumnLayout {
        spacing: 0
        Layout.fillWidth: true

        RuText {
          text: account.amq.username
          kind: "heading"
          Layout.fillWidth: true
        }
        RuText {
          text: account.amq.status
          kind: "note"
          Layout.fillWidth: true
        }
      }
    }
    RuButton {
      text: qsTr("Sign out")
      iconName: "logout"
      onClicked: account.amq.disconnectFromServer()
    }
  }
}
