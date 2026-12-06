import QtQuick
import QtQuick.Layouts
import Amq

// Who is signed in: avatar, name, level with its experience bar, and the currencies held.
GridLayout {
  id: profile

  required property AmqController amq
  property bool compact

  readonly property var avatars: amq.avatars

  columns: compact ? 1 : 2
  columnSpacing: Theme.space5
  rowSpacing: Theme.space3

  RowLayout {
    spacing: Theme.space4
    Layout.fillWidth: true

    RuAvatar {
      name: profile.amq.username
      source: profile.amq.avatarUrl
      size: profile.compact ? 56 : 68
    }
    ColumnLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuText {
        text: profile.compact ? profile.amq.username : qsTr("Welcome back, %1").arg(profile.amq.username)
        kind: "display"
        font.pixelSize: profile.compact ? Theme.sizeXl : Theme.size2xl - 6
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      XpBar {
        visible: profile.avatars.xpForLevel > 0
        level: profile.avatars.level
        current: profile.avatars.xpIntoLevel
        total: profile.avatars.xpForLevel
        ratio: profile.avatars.xpRatio
        Layout.fillWidth: true
        Layout.maximumWidth: 420
      }
    }
  }
  RowLayout {
    spacing: Theme.space2
    Layout.alignment: profile.compact ? Qt.AlignLeft : Qt.AlignRight | Qt.AlignVCenter

    CurrencyChip {
      picture: Cdn.ticket(2, 30)
      fallbackIcon: "star"
      amount: profile.avatars.tickets
      accessibleName: qsTr("Tickets")
    }
    CurrencyChip {
      picture: Cdn.noteIcon()
      fallbackIcon: "music"
      amount: profile.avatars.notes
      accessibleName: qsTr("Notes")
    }
    CurrencyChip {
      picture: Cdn.currency("rhythm")
      fallbackIcon: "music"
      amount: profile.avatars.rhythm
      accessibleName: qsTr("Rhythm")
    }
  }
}
