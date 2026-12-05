import QtQuick
import QtQuick.Layouts
import Amq

// The last games played on this device, newest first. Tap a game to see its songs and your answers.
Item {
  id: page

  required property AmqController amq

  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space4 : Theme.space6
  readonly property int maxContentWidth: 760

  ColumnLayout {
    id: column
    anchors.fill: parent
    anchors.margins: page.gutter
    spacing: Theme.space4

    RowLayout {
      spacing: Theme.space3
      Layout.fillWidth: true
      Layout.maximumWidth: page.maxContentWidth

      RuPageHeader {
        title: qsTr("History")
        note: qsTr("Last %n game(s).", "", page.amq.history.games.length)
        Layout.fillWidth: true
      }
      RuButton {
        visible: page.amq.history.games.length > 0
        text: qsTr("Clear")
        iconName: "trash"
        variant: "ghost"
        onClicked: clearConfirm.open()

        RuConfirm {
          id: clearConfirm
          text: qsTr("Clear history?")
          confirmText: qsTr("Clear")
          y: parent.height + Theme.space2
          x: parent.width - width
          onConfirmed: page.amq.history.clear()
        }
      }
    }

    RuText {
      visible: page.amq.history.games.length === 0
      text: qsTr("No games yet.")
      kind: "note"
      Layout.fillWidth: true
    }

    RuFlickable {
      contentWidth: width
      contentHeight: games.implicitHeight + Theme.shadow
      Layout.fillWidth: true
      Layout.fillHeight: true
      Layout.maximumWidth: page.maxContentWidth

      ColumnLayout {
        id: games
        width: parent.width - Theme.shadow
        spacing: Theme.space3

        Repeater {
          model: page.amq.history.games

          delegate: HistoryGameCard {
            required property var modelData

            game: modelData
            Layout.fillWidth: true
          }
        }
      }
    }
  }
}
