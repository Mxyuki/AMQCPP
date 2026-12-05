import QtQuick
import QtQuick.Layouts
import Amq

// Accounts saved by an older version, locked behind its passphrase: unlocked once, they need it no more.
ColumnLayout {
  id: view

  required property AmqController amq

  signal skip

  spacing: Theme.space4

  function unlock() {
    if (passphraseField.text.length === 0) {
      passphraseField.error = qsTr("Enter your passphrase.")
      passphraseField.focusInput()
      return
    }
    if (amq.accounts.unlock(passphraseField.text))
      return
    passphraseField.error = qsTr("Wrong passphrase.")
    passphraseField.focusInput()
  }

  RuPageHeader {
    title: qsTr("Welcome back")
    note: qsTr("Accounts locked.")
    titleSize: Theme.sizeXl + 7
    Layout.fillWidth: true
  }

  RuField {
    id: passphraseField
    label: qsTr("Passphrase")
    echoMode: TextInput.Password
    revealable: true
    Layout.fillWidth: true
    Component.onCompleted: focusInput()
    onTextChanged: error = ""
    onAccepted: view.unlock()
  }

  RuButton {
    text: qsTr("Unlock")
    variant: "primary"
    Layout.fillWidth: true
    onClicked: view.unlock()
  }

  ColumnLayout {
    spacing: Theme.space1
    Layout.alignment: Qt.AlignHCenter

    RuButton {
      text: qsTr("Other account")
      variant: "ghost"
      Layout.alignment: Qt.AlignHCenter
      onClicked: view.skip()
    }
    RuButton {
      text: qsTr("Forget saved accounts")
      variant: "ghost"
      Layout.alignment: Qt.AlignHCenter
      onClicked: forgetDialog.open()
    }
  }

  RuDialog {
    id: forgetDialog
    title: qsTr("Forget all saved accounts?")
    text: qsTr("Saved accounts erased here.")
    confirmText: qsTr("Forget accounts")
    onConfirmed: view.amq.accounts.forgetAll()
  }
}
