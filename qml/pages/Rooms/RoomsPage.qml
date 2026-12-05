import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// Every open quiz room, live. The list is tracked from sign-in on, so it is ready when this page opens.
// On a phone the toolbar is a single line: height is for rooms, not for controls.
Item {
  id: page

  required property AmqController amq

  readonly property var rooms: amq.rooms
  readonly property var filter: amq.rooms.list
  readonly property bool compact: width < Theme.compactWidth
  readonly property int gutter: compact ? Theme.space3 : Theme.space6
  readonly property int cardWidth: 300
  readonly property int columns: Math.max(1, Math.floor((list.width + Theme.space3) / (cardWidth + Theme.space3)))
  readonly property bool filtered: filter.searchText.length > 0 || filters.activeCount > 0

  signal joinRequested(int roomId, string roomName, bool isPrivate, bool watch)
  signal hostRequested
  signal customQuizRequested

  function clearFilters() {
    searchField.text = ""
    filters.clear()
  }

  RoomDetailsDialog {
    id: details
    amq: page.amq
  }

  ColumnLayout {
    anchors.fill: parent
    anchors.margins: page.gutter
    anchors.bottomMargin: 0
    spacing: Theme.space3

    RuPageHeader {
      visible: !page.compact
      title: qsTr("Rooms")
      note: page.rooms.loading ? qsTr("Looking for open rooms…")
          : (page.filter.count === 1 ? qsTr("1 room open right now.")
                                     : qsTr("%1 rooms open right now.").arg(page.filter.count))
      Layout.fillWidth: true
    }

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuField {
        id: searchField
        label: qsTr("Search rooms")
        labelVisible: false
        leadingIcon: "search"
        placeholderText: page.rooms.loading ? qsTr("Search rooms")
            : qsTr("Search %1 rooms, hosts, players").arg(page.filter.count)
        Layout.fillWidth: true
        Layout.maximumWidth: 560
        onTextChanged: page.filter.searchText = text
      }
      RuButton {
        text: qsTr("Host")
        iconName: "plus"
        onClicked: page.hostRequested()
      }
      RuButton {
        iconOnly: true
        iconName: "book"
        accessibleName: qsTr("Custom quiz")
        onClicked: page.customQuizRequested()
      }
      RuButton {
        text: filters.activeCount > 0 ? qsTr("Filters · %1").arg(filters.activeCount) : qsTr("Filters")
        iconName: "rows"
        variant: filters.activeCount > 0 ? "secondary" : "default"
        onClicked: filters.toggle()

        RoomFilters {
          id: filters
          filter: page.filter
          y: parent.height + Theme.space2
          x: parent.width - width
        }
      }
    }

    RuNotice {
      visible: page.rooms.error.length > 0
      kind: "danger"
      title: qsTr("About that room")
      text: page.rooms.error
      Layout.fillWidth: true

      RuButton {
        text: qsTr("Dismiss")
        onClicked: page.rooms.dismissError()
      }
    }

    Item {
      Layout.fillWidth: true
      Layout.fillHeight: true

      RuFlickable {
        id: list
        anchors.fill: parent
        contentWidth: width
        contentHeight: grid.implicitHeight + Theme.space5
        ScrollBar.vertical: ScrollBar {}

        GridLayout {
          id: grid
          width: list.width - Theme.shadow - (list.ScrollBar.vertical.visible ? list.ScrollBar.vertical.width : 0)
          columns: page.columns
          columnSpacing: Theme.space3
          rowSpacing: Theme.space3
          uniformCellWidths: true

          Repeater {
            model: page.filter

            delegate: RoomCard {
              required property var model

              roomId: model.roomId
              name: model.name
              host: model.host
              hostAvatarUrl: model.hostAvatarUrl
              mode: model.mode
              playerCount: model.playerCount
              capacity: model.capacity
              spectatorCount: model.spectatorCount
              songCount: model.songCount
              songsLeft: model.songsLeft
              guessTime: model.guessTime
              isPrivate: model.isPrivate
              inLobby: model.inLobby
              canJoin: model.canJoin
              friends: model.friends
              friendCount: model.friendCount
              kinds: model.kinds
              difficulty: model.difficulty
              teamSize: model.teamSize
              midGameJoin: model.midGameJoin
              busy: page.rooms.joining
              Layout.fillWidth: true
              Layout.fillHeight: true
              Layout.alignment: Qt.AlignTop
              onJoinRequested: page.joinRequested(roomId, name, isPrivate, false)
              onWatchRequested: page.joinRequested(roomId, name, isPrivate, true)
              onDetailsRequested: details.show(roomId, name)
            }
          }
        }
      }

      ColumnLayout {
        anchors.centerIn: parent
        visible: page.rooms.loading
        spacing: Theme.space3

        RuKira {
          spinning: page.rooms.loading
          size: 28
          Layout.alignment: Qt.AlignHCenter
        }
        RuText {
          text: qsTr("Looking for open rooms…")
          kind: "note"
          Layout.alignment: Qt.AlignHCenter
        }
      }
      ColumnLayout {
        anchors.centerIn: parent
        visible: !page.rooms.loading && page.filter.count === 0
        spacing: Theme.space3
        width: Math.min(parent.width, 320)

        RuText {
          text: page.filtered ? qsTr("No room matches") : qsTr("No open rooms")
          kind: "heading"
          Layout.alignment: Qt.AlignHCenter
        }
        RuText {
          text: page.filtered ? qsTr("Loosen the filters.")
                              : qsTr("No rooms yet.")
          kind: "note"
          horizontalAlignment: Text.AlignHCenter
          Layout.fillWidth: true
        }
        RuButton {
          visible: page.filtered
          text: qsTr("Clear filters")
          Layout.alignment: Qt.AlignHCenter
          onClicked: page.clearFilters()
        }
      }
    }
  }
}
