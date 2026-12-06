import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// The ticket rolls: the resonance counter, an optional focus bought with tokens, and the 1 and 10 roll buttons.
RuFlickable {
  id: panel

  required property AmqController amq

  readonly property var avatars: amq.avatars
  readonly property int focusId: focusSelect.currentItem ? focusSelect.currentItem.id : 0
  readonly property int maxContentWidth: 640

  signal rollRequested(int amount, int targetId)
  signal targetPicked(int avatarId, int colorId)

  function rollable(amount) {
    // The reads tie the binding to the purse, which canRoll reads in C++.
    return avatars.tickets >= 0 && avatars.avatarTokens >= 0 && !avatars.rolling
           && avatars.canRoll(amount, focusId)
  }

  contentWidth: width
  contentHeight: content.implicitHeight + Theme.shadowLarge
  ScrollBar.vertical: ScrollBar {}

  ColumnLayout {
    id: content
    width: Math.min(panel.width - Theme.shadowLarge, panel.maxContentWidth)
    spacing: Theme.space4

    ResonanceCard {
      amq: panel.amq
      Layout.fillWidth: true
      onTargetPicked: (avatarId, colorId) => panel.targetPicked(avatarId, colorId)
    }

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuSelect {
        id: focusSelect
        label: qsTr("Token focus")
        placeholderText: qsTr("No focus")
        model: panel.avatars.rollTargets
        textRole: "name"
        Layout.fillWidth: true
      }
      RuButton {
        visible: focusSelect.currentIndex >= 0
        iconName: "close"
        iconOnly: true
        accessibleName: qsTr("No focus")
        variant: "ghost"
        Layout.alignment: Qt.AlignBottom
        onClicked: focusSelect.currentIndex = -1
      }
    }
    RuText {
      text: focusSelect.currentIndex >= 0 ? qsTr("Half the rolls land on it.") : qsTr("Tokens aim the rolls.")
      kind: "note"
      Layout.fillWidth: true
    }

    RowLayout {
      spacing: Theme.space3
      Layout.fillWidth: true

      RollButton {
        amount: 1
        ticketCost: panel.avatars.rollPrice
        tokenCost: panel.focusId > 0 ? panel.avatars.tokensPerRoll : 0
        enabled: panel.rollable(1)
        Layout.fillWidth: true
        onClicked: panel.rollRequested(1, panel.focusId)
      }
      RollButton {
        amount: 10
        ticketCost: 10 * panel.avatars.rollPrice
        tokenCost: panel.focusId > 0 ? 10 * panel.avatars.tokensPerRoll : 0
        highlighted: true
        enabled: panel.rollable(10)
        Layout.fillWidth: true
        onClicked: panel.rollRequested(10, panel.focusId)
      }
    }

    RuNotice {
      visible: panel.avatars.status.length > 0
      kind: "info"
      title: qsTr("Avatars")
      text: panel.avatars.status
      Layout.fillWidth: true
    }
  }
}
