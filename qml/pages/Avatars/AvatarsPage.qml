import QtQuick
import QtQuick.Layouts
import Amq

// The avatar space: the skins owned and the whole shop in one grid, and the ticket rolls with their resonance
// counter. The purse stays on top of both.
Item {
  id: page

  required property AmqController amq

  readonly property var avatars: amq.avatars
  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space4 : Theme.space6

  function roll(amount, targetId) {
    if (!avatars.canRoll(amount, targetId))
      return
    rollShow.start(amount)
    avatars.roll(amount, targetId)
  }

  ColumnLayout {
    anchors.fill: parent
    anchors.margins: page.gutter
    spacing: Theme.space3

    GridLayout {
      columns: page.compact ? 1 : 2
      columnSpacing: Theme.space4
      rowSpacing: Theme.space2
      Layout.fillWidth: true

      RuPageHeader {
        title: qsTr("Avatars")
        note: qsTr("%1 / %2 skins").arg(page.avatars.ownedCount).arg(page.avatars.skinCount)
        Layout.fillWidth: true
      }
      Flow {
        spacing: Theme.space2
        Layout.alignment: page.compact ? Qt.AlignLeft : Qt.AlignRight | Qt.AlignVCenter
        Layout.fillWidth: page.compact

        CurrencyChip {
          picture: Cdn.ticket(2, 30)
          fallbackIcon: "star"
          amount: page.avatars.tickets
          accessibleName: qsTr("Tickets")
        }
        CurrencyChip {
          picture: Cdn.badge("avatar-token.webp", 50)
          fallbackIcon: "diamond"
          amount: page.avatars.avatarTokens
          accessibleName: qsTr("Avatar tokens")
        }
        CurrencyChip {
          picture: Cdn.noteIcon()
          fallbackIcon: "music"
          amount: page.avatars.notes
          accessibleName: qsTr("Notes")
        }
        CurrencyChip {
          picture: Cdn.currency("rhythm")
          fallbackIcon: "music"
          amount: page.avatars.rhythm
          accessibleName: qsTr("Rhythm")
        }
      }
    }

    RuTabs {
      id: tabs
      model: [qsTr("Collection"), qsTr("Rolls")]
      Layout.fillWidth: true
    }

    StackLayout {
      currentIndex: tabs.currentIndex
      Layout.fillWidth: true
      Layout.fillHeight: true

      AvatarCollection {
        amq: page.amq
        onSkinPicked: (avatarId, colorId) => skinDialog.show(avatarId, colorId)
      }
      GachaPanel {
        id: gacha
        amq: page.amq
        onRollRequested: (amount, targetId) => page.roll(amount, targetId)
        onTargetPicked: (avatarId, colorId) => skinDialog.show(avatarId, colorId)
      }
    }
  }


  SkinDialog {
    id: skinDialog
    amq: page.amq
  }

  RollShow {
    id: rollShow
    amq: page.amq
    onAgainRequested: amount => page.roll(amount, gacha.focusId)
  }
}
