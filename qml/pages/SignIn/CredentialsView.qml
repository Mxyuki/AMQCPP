import QtQuick
import QtQuick.Layouts
import Amq

// Username and password, with the option to keep the account in the encrypted file.
ColumnLayout {
  id: view

  required property AmqController amq
  property bool canGoBack: false

  signal back

  readonly property bool vaultLocked: amq.accounts.vaultState === AccountsModel.VaultState.Locked

  spacing: Theme.space4

  function submit() {
    usernameField.error = usernameField.text.trim().length === 0 ? qsTr("Enter your username.") : ""
    passwordField.error = passwordField.text.length === 0 ? qsTr("Enter your password.") : ""
    const firstInvalid = [usernameField, passwordField].find(field => field.hasError)
    if (firstInvalid) {
      firstInvalid.focusInput()
      return
    }
    amq.signIn(usernameField.text.trim(), passwordField.text, remember.checked && !vaultLocked)
  }

  RuPageHeader {
    title: qsTr("Sign in")
    note: qsTr("Your AMQ account.")
    titleSize: Theme.sizeXl + 7
    Layout.fillWidth: true
  }

  RuField {
    id: usernameField
    label: qsTr("Username")
    required: true
    placeholderText: qsTr("e.g. ruruka")
    Layout.fillWidth: true
    onTextChanged: error = ""
    onAccepted: passwordField.focusInput()
  }
  RuField {
    id: passwordField
    label: qsTr("Password")
    required: true
    echoMode: TextInput.Password
    revealable: true
    Layout.fillWidth: true
    onTextChanged: error = ""
    onAccepted: view.submit()
  }

  RuCheck {
    id: remember
    visible: !view.vaultLocked
    checked: true
    text: qsTr("Remember me")
    Layout.fillWidth: true
  }

  RuButton {
    text: view.amq.busy ? qsTr("Signing in…") : qsTr("Sign in")
    variant: "primary"
    busy: view.amq.busy
    Layout.fillWidth: true
    onClicked: view.submit()
  }
  RuButton {
    visible: view.canGoBack
    variant: "ghost"
    text: qsTr("Back to saved accounts")
    iconName: "chevron-left"
    Layout.alignment: Qt.AlignHCenter
    onClicked: view.back()
  }
}
