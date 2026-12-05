import QtQuick
import QtQuick.Layouts
import Amq

// The player's game options, kept by the server with the account: automatic skip votes, and the anime list the
// songs are drawn from.
ColumnLayout {
  id: game

  required property AmqController amq

  readonly property var settings: amq.settings

  spacing: Theme.space4

  RuSurface {
    implicitHeight: skipping.implicitHeight + 2 * Theme.space5
    Layout.fillWidth: true

    ColumnLayout {
      id: skipping
      anchors.fill: parent
      anchors.margins: Theme.space5
      spacing: Theme.space2

      RuText {
        text: qsTr("Skipping")
        kind: "heading"
        Layout.fillWidth: true
      }
      RuCheck {
        text: qsTr("Skip after answering")
        checked: game.settings.autoSkipGuess
        Layout.fillWidth: true
        onToggled: game.settings.autoSkipGuess = checked
      }
      RuCheck {
        text: qsTr("Skip the reveal")
        checked: game.settings.autoSkipReplay
        Layout.fillWidth: true
        onToggled: game.settings.autoSkipReplay = checked
      }
      RuText {
        text: qsTr("Needs everyone's vote.")
        kind: "meta"
        Layout.fillWidth: true
      }
    }
  }

  AnimeListSettings {
    settings: game.settings
    Layout.fillWidth: true
  }
}
