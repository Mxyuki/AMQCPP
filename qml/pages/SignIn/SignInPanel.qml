import QtQuick
import QtQuick.Layouts
import Amq

// The notebook page on the sign-in screen. It shows one of three views depending on the saved accounts.
Item {
  id: panel

  required property AmqController amq

  property bool addingAccount: false
  property bool skipSavedAccounts: false

  readonly property int vaultState: amq.accounts.vaultState
  readonly property string view: {
    if (vaultState === AccountsModel.VaultState.Locked && !skipSavedAccounts)
      return "unlock"
    if (vaultState === AccountsModel.VaultState.Unlocked && amq.accounts.count > 0 && !addingAccount)
      return "picker"
    return "credentials"
  }

  implicitWidth: page.implicitWidth
  implicitHeight: page.implicitHeight

  RuNotebookPage {
    id: page
    anchors.fill: parent

    Loader {
      Layout.fillWidth: true
      sourceComponent: {
        switch (panel.view) {
        case "unlock": return unlockView
        case "picker": return pickerView
        default: return credentialsView
        }
      }
    }
    SignInStatus {
      amq: panel.amq
      Layout.fillWidth: true
    }
  }

  RuTape {
    x: panel.width - width - Theme.space5
    y: -height / 2 + 2
    tint: Theme.tapeSky
  }

  Component {
    id: unlockView
    UnlockView {
      amq: panel.amq
      onSkip: panel.skipSavedAccounts = true
    }
  }
  Component {
    id: pickerView
    AccountPickerView {
      amq: panel.amq
      onAddAccount: panel.addingAccount = true
    }
  }
  Component {
    id: credentialsView
    CredentialsView {
      amq: panel.amq
      canGoBack: panel.addingAccount || panel.skipSavedAccounts
      onBack: {
        panel.addingAccount = false
        panel.skipSavedAccounts = false
      }
    }
  }
}
