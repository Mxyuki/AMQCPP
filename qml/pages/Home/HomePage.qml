import QtQuick
import QtQuick.Layouts
import Amq

// The first page after signing in: who is online, what to do next, what is coming.
Item {
  id: page

  required property AmqController amq

  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space4 : Theme.space6
  readonly property int maxContentWidth: 960

  signal browseRooms
  signal hostRequested
  signal customQuizRequested
  signal openDeveloperTools
  signal historyRequested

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

      RowLayout {
        spacing: Theme.space4
        Layout.fillWidth: true

        RuAvatar {
          name: page.amq.username
          source: page.amq.avatarUrl
          size: page.compact ? 56 : 72
        }
        RuPageHeader {
          title: qsTr("Home")
          note: qsTr("Welcome back, %1.").arg(page.amq.username)
          Layout.fillWidth: true
        }
      }

      RuSurface {
        id: hero
        implicitHeight: heroBody.implicitHeight + 2 * Theme.space5
        shadowSize: Theme.shadowLarge
        Layout.fillWidth: true
        Layout.rightMargin: Theme.shadowLarge

        ColumnLayout {
          id: heroBody
          anchors.fill: parent
          anchors.margins: Theme.space5
          spacing: Theme.space3

          RowLayout {
            spacing: Theme.space2

            Rectangle {
              width: 10
              height: 10
              radius: 5
              color: Theme.success
              border.width: 1
              border.color: Theme.ink
            }
            RuText {
              text: qsTr("Connected")
              kind: "label"
              color: Theme.success
            }
          }
          RuText {
            text: qsTr("Ready to join a room?")
            kind: "title"
            Layout.fillWidth: true
          }
          RuText {
            text: qsTr("Join or host a room.")
            kind: "body"
            color: Theme.textSoft
            Layout.fillWidth: true
          }
          Flow {
            spacing: Theme.space3
            Layout.fillWidth: true

            RuButton {
              text: qsTr("Browse rooms")
              variant: "primary"
              iconName: "users"
              onClicked: page.browseRooms()
            }
            RuButton {
              text: qsTr("Host a room")
              iconName: "plus"
              onClicked: page.hostRequested()
            }
            RuButton {
              text: qsTr("Custom quiz")
              iconName: "book"
              onClicked: page.customQuizRequested()
            }
            RuButton {
              text: qsTr("History")
              iconName: "history"
              onClicked: page.historyRequested()
            }
            RuButton {
              text: qsTr("Developer tools")
              variant: "ghost"
              onClicked: page.openDeveloperTools()
            }
          }
        }
        RuKira {
          x: parent.width - width - Theme.space5
          y: Theme.space4
          size: 26
          visible: !page.compact
        }
      }

      RuText {
        text: qsTr("Coming soon")
        kind: "heading"
        Layout.fillWidth: true
      }
      GridLayout {
        columns: page.compact ? 1 : 2
        columnSpacing: Theme.space4
        rowSpacing: Theme.space4
        Layout.fillWidth: true
        Layout.rightMargin: Theme.shadow

        HomeCard {
          iconName: "music"
          title: qsTr("Song library")
          note: qsTr("Anime and songs.")
          tilt: 0.8
          Layout.fillWidth: true
          Layout.preferredWidth: 1
        }
      }
    }
  }
}
