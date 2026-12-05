import QtQuick
import QtQuick.Layouts
import Amq

// What the connection is doing right now: progress, an error, or the "already online" question.
ColumnLayout {
  id: status

  required property AmqController amq

  spacing: Theme.space3

  RowLayout {
    visible: status.amq.busy
    spacing: Theme.space2
    Layout.alignment: Qt.AlignHCenter

    RuKira { spinning: status.amq.busy }
    RuText {
      kind: "note"
      text: status.amq.status
    }
  }

  RuNotice {
    visible: status.amq.askingTakeover
    kind: "warning"
    title: qsTr("This account is already online")
    text: qsTr("Signs the other one out.")
    Layout.fillWidth: true

    RuButton {
      text: qsTr("Take over the session")
      variant: "secondary"
      onClicked: status.amq.takeOverSession()
    }
  }

  RuNotice {
    visible: status.amq.statusIsError && !status.amq.busy && !status.amq.askingTakeover
    kind: "danger"
    title: qsTr("Couldn't sign in")
    text: status.amq.status
    Layout.fillWidth: true
  }
}
