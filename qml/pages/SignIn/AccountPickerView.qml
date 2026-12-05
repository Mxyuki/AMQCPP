import QtQuick
import QtQuick.Layouts
import Amq

// Unlocked saved accounts: one tap to switch between them.
ColumnLayout {
  id: view

  required property AmqController amq

  property string pendingId
  property string pendingName

  signal addAccount

  spacing: Theme.space4

  RuPageHeader {
    title: qsTr("Pick an account")
    note: qsTr("Tap one to jump right in.")
    titleSize: Theme.sizeXl + 7
    Layout.fillWidth: true
  }

  ColumnLayout {
    spacing: Theme.space3
    Layout.fillWidth: true
    Layout.rightMargin: Theme.shadow

    Repeater {
      model: view.amq.accounts

      AccountCard {
        required property string id

        enabled: !view.amq.busy
        Layout.fillWidth: true
        onChosen: view.amq.signInSaved(id)
        onRemoveRequested: {
          view.pendingId = id
          view.pendingName = username
          removeDialog.open()
        }
      }
    }
  }

  RuButton {
    text: qsTr("Add another account")
    iconName: "plus"
    Layout.alignment: Qt.AlignHCenter
    onClicked: view.addAccount()
  }

  RuDialog {
    id: removeDialog
    title: qsTr("Remove %1?").arg(view.pendingName)
    text: qsTr("Only removed here.")
    confirmText: qsTr("Remove account")
    onConfirmed: view.amq.accounts.remove(view.pendingId)
  }
}
