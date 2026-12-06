import QtQuick
import QtQuick.Layouts
import Amq

// The first page after signing in: the player's level and currencies, the way into a game, today's ranked game,
// and every other part of the app as a tile.
Item {
  id: page

  required property AmqController amq

  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space4 : Theme.space6
  readonly property int maxContentWidth: 980
  readonly property var avatars: amq.avatars

  signal browseRooms
  signal hostRequested
  signal customQuizRequested
  signal openDeveloperTools
  signal historyRequested
  signal libraryRequested
  signal trainingRequested
  signal avatarsRequested

  RuFlickable {
    id: scroller
    anchors.fill: parent
    contentWidth: width
    contentHeight: content.implicitHeight + 2 * page.gutter

    ColumnLayout {
      id: content
      x: Math.max(page.gutter, (scroller.width - width) / 2)
      y: page.gutter
      width: Math.min(scroller.width - 2 * page.gutter, page.maxContentWidth)
      spacing: Theme.space5

      HomeProfile {
        amq: page.amq
        compact: page.compact
        Layout.fillWidth: true
      }

      HomePlayCard {
        compact: page.compact
        Layout.fillWidth: true
        Layout.rightMargin: Theme.shadowLarge
        onBrowseRooms: page.browseRooms()
        onHostRequested: page.hostRequested()
      }

      RankedCard {
        amq: page.amq
        Layout.fillWidth: true
        Layout.rightMargin: Theme.shadow
        onScheduleRequested: schedule.show()
      }

      GridLayout {
        columns: content.width >= 900 ? 3 : (content.width >= 540 ? 2 : 1)
        columnSpacing: Theme.space4
        rowSpacing: Theme.space4
        uniformCellWidths: true
        Layout.fillWidth: true
        Layout.rightMargin: Theme.shadowLarge
        Layout.bottomMargin: Theme.shadowLarge

        HomeTile {
          title: qsTr("Custom quiz")
          note: qsTr("Official and community quizzes")
          art: Cdn.gameCategory("custom")
          implicitHeight: page.compact ? 104 : 128
          Layout.fillWidth: true
          onClicked: page.customQuizRequested()
        }
        HomeTile {
          title: qsTr("Training")
          note: qsTr("Your songs due today")
          art: Cdn.gameCategory("solo")
          implicitHeight: page.compact ? 104 : 128
          Layout.fillWidth: true
          onClicked: page.trainingRequested()
        }
        HomeTile {
          title: qsTr("Avatars")
          note: qsTr("Skins, rolls and favorites")
          art: page.avatars.portrait
          fill: Theme.blond
          implicitHeight: page.compact ? 104 : 128
          Layout.fillWidth: true
          onClicked: page.avatarsRequested()
        }
        HomeTile {
          title: qsTr("Library")
          note: qsTr("Every song in AMQ")
          art: Cdn.gameCategory("jam")
          implicitHeight: page.compact ? 104 : 128
          Layout.fillWidth: true
          onClicked: page.libraryRequested()
        }
        HomeTile {
          title: qsTr("History")
          note: qsTr("Your last games")
          iconName: "history"
          implicitHeight: page.compact ? 104 : 128
          Layout.fillWidth: true
          onClicked: page.historyRequested()
        }
        HomeTile {
          title: qsTr("Developer tools")
          note: qsTr("Socket commands")
          iconName: "settings"
          fill: Theme.sunken
          implicitHeight: page.compact ? 104 : 128
          Layout.fillWidth: true
          onClicked: page.openDeveloperTools()
        }
      }
    }
  }

  RankedScheduleDialog {
    id: schedule
    amq: page.amq
  }
}
