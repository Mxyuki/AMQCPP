import QtQuick
import QtQuick.Layouts
import Amq

// The signed-in app: a sidebar on a wide window, a bottom bar on a phone. The friend list slides in from the right
// on every page, so joining or inviting a friend never means leaving what you are doing.
Item {
  id: shell

  required property AmqController amq

  readonly property bool compact: width < Theme.compactWidth
  readonly property int sidebarWidth: 220
  readonly property int friendsWidth: compact ? width : 360
  readonly property int homeIndex: 0
  readonly property int roomsIndex: 1
  readonly property int lobbyIndex: 2
  readonly property int settingsIndex: 3
  readonly property int historyIndex: 4
  readonly property int libraryIndex: 5
  readonly property int trainingIndex: 6
  readonly property int avatarsIndex: 7
  readonly property string unreadBadge: amq.lobby.unread > 0 ? String(amq.lobby.unread) : ""
  // Unread messages take the friends badge over from the online count.
  readonly property int unreadMessages: amq.messages.unread
  readonly property string friendsBadge: unreadMessages > 0 ? String(unreadMessages)
                                         : amq.friends.onlineCount > 0 ? String(amq.friends.onlineCount) : ""
  readonly property color friendsBadgeColor: unreadMessages > 0 ? Theme.strawberry : Theme.scoopMint

  // The keyboard covers the bottom bar rather than lifting it, so only the page and its field rise.
  readonly property real keyboardShelter: bottomBarFrame.visible ? bottomBarFrame.height : 0

  property int currentIndex: homeIndex

  property bool friendsOpen: false



  onFriendsOpenChanged: {
    if (!friendsOpen)
      amq.messages.close()
  }

  function openDeveloperTools() {
    settings.tabIndex = settings.developerTab
    show(settingsIndex)
  }

  // Back from a room asks first, then lands on the room list; from anywhere else it leaves the app.
  function goBack() {
    if (friendsOpen && amq.messages.partner.length > 0) {
      amq.messages.close()
      return true
    }
    if (friendsOpen) {
      friendsOpen = false
      return true
    }
    if (currentIndex !== lobbyIndex || !amq.lobby.active)
      return false
    leaveDialog.open()
    return true
  }

  function show(index) {
    currentIndex = index
    if (compact)
      friendsOpen = false
  }

  function requestJoin(roomId, roomName, isPrivate, watch) {
    if (!isPrivate) {
      if (watch)
        amq.rooms.spectate(roomId)
      else
        amq.rooms.join(roomId)
      return
    }
    passwordDialog.roomId = roomId
    passwordDialog.roomName = roomName
    passwordDialog.watching = watch
    passwordDialog.open()
  }

  Connections {
    target: shell.amq.lobby

    function onEntered() {
      shell.show(shell.lobbyIndex)
    }
    function onEnded() {
      if (shell.currentIndex === shell.lobbyIndex)
        shell.show(shell.roomsIndex)
    }
  }

  Shortcut {
    sequence: "Esc"
    enabled: shell.friendsOpen && !passwordDialog.visible && !profileDialog.visible && !hostDialog.visible
    onActivated: shell.friendsOpen = false
  }

  RowLayout {
    anchors.fill: parent
    spacing: 0

    Rectangle {
      visible: !shell.compact
      color: Theme.sunken
      Layout.preferredWidth: shell.sidebarWidth
      Layout.fillHeight: true

      Rectangle {
        anchors.right: parent.right
        width: Theme.outline
        height: parent.height
        color: Theme.ink
      }
      ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.space4
        anchors.rightMargin: Theme.space4 + Theme.outline
        spacing: Theme.space2

        RowLayout {
          spacing: Theme.space2
          Layout.bottomMargin: Theme.space4

          AppLogo {
            size: 30
          }
          RuText {
            text: qsTr("AMQ Client")
            kind: "title"
            font.pixelSize: Theme.sizeLg
            wrapMode: Text.NoWrap
          }
        }
        RuSpineTab {
          text: qsTr("Home")
          iconName: "home"
          selected: shell.currentIndex === shell.homeIndex
          Layout.fillWidth: true
          onClicked: shell.show(shell.homeIndex)
        }
        RuSpineTab {
          text: qsTr("Rooms")
          iconName: "users"
          selected: shell.currentIndex === shell.roomsIndex
          Layout.fillWidth: true
          onClicked: shell.show(shell.roomsIndex)
        }
        RuSpineTab {
          text: qsTr("Training")
          iconName: "calendar"
          selected: shell.currentIndex === shell.trainingIndex
          Layout.fillWidth: true
          onClicked: shell.show(shell.trainingIndex)
        }
        RuSpineTab {
          text: qsTr("Avatars")
          iconName: "user"
          selected: shell.currentIndex === shell.avatarsIndex
          Layout.fillWidth: true
          onClicked: shell.show(shell.avatarsIndex)
        }
        RuSpineTab {
          text: qsTr("Library")
          iconName: "music"
          selected: shell.currentIndex === shell.libraryIndex
          Layout.fillWidth: true
          onClicked: shell.show(shell.libraryIndex)
        }
        RuSpineTab {
          text: qsTr("History")
          iconName: "history"
          selected: shell.currentIndex === shell.historyIndex
          Layout.fillWidth: true
          onClicked: shell.show(shell.historyIndex)
        }
        RuSpineTab {
          visible: shell.amq.lobby.active
          text: qsTr("Room")
          iconName: "play"
          badge: shell.unreadBadge
          selected: shell.currentIndex === shell.lobbyIndex
          Layout.fillWidth: true
          onClicked: shell.show(shell.lobbyIndex)
        }
        Item {
          Layout.fillHeight: true
        }
        RuSpineTab {
          text: qsTr("Friends")
          iconName: "heart"
          badge: shell.friendsBadge
          badgeColor: shell.friendsBadgeColor
          selected: shell.friendsOpen
          Layout.fillWidth: true
          onClicked: shell.friendsOpen = !shell.friendsOpen
        }
        RuSpineTab {
          text: qsTr("Settings")
          iconName: "settings"
          selected: shell.currentIndex === shell.settingsIndex
          Layout.fillWidth: true
          onClicked: shell.show(shell.settingsIndex)
        }
      }
    }

    ColumnLayout {
      spacing: 0
      Layout.fillWidth: true
      Layout.fillHeight: true

      StackLayout {
        currentIndex: shell.currentIndex
        Layout.fillWidth: true
        Layout.fillHeight: true

        HomePage {
          amq: shell.amq
          onBrowseRooms: shell.show(shell.roomsIndex)
          onHostRequested: hostDialog.show("host")
          onCustomQuizRequested: customQuizDialog.show()
          onOpenDeveloperTools: shell.openDeveloperTools()
          onHistoryRequested: shell.show(shell.historyIndex)
          onLibraryRequested: shell.show(shell.libraryIndex)
          onTrainingRequested: shell.show(shell.trainingIndex)
          onAvatarsRequested: shell.show(shell.avatarsIndex)
        }
        RoomsPage {
          amq: shell.amq
          onJoinRequested: (roomId, roomName, isPrivate, watch) =>
              shell.requestJoin(roomId, roomName, isPrivate, watch)
          onHostRequested: hostDialog.show("host")
          onCustomQuizRequested: customQuizDialog.show()
        }
        RoomPage {
          amq: shell.amq
          onProfileRequested: name => profileDialog.show(name)
          onSettingsRequested: hostDialog.show("edit")
        }
        SettingsPage {
          id: settings
          amq: shell.amq
        }
        HistoryPage {
          amq: shell.amq
        }
        LibraryPage {
          amq: shell.amq
        }
        TrainingPage {
          amq: shell.amq
        }
        AvatarsPage {
          amq: shell.amq
        }
      }
      Rectangle {
        id: bottomBarFrame
        visible: shell.compact
        color: Theme.sunken
        Layout.fillWidth: true
        implicitHeight: bottomBar.implicitHeight + 2 * Theme.space2 + Theme.outline

        Rectangle {
          width: parent.width
          height: Theme.outline
          color: Theme.ink
        }
        RowLayout {
          id: bottomBar
          anchors.fill: parent
          anchors.margins: Theme.space2
          anchors.topMargin: Theme.space2 + Theme.outline
          spacing: Theme.space1

          RuSpineTab {
            text: qsTr("Home")
            iconName: "home"
            stacked: true
            selected: shell.currentIndex === shell.homeIndex
            Layout.fillWidth: true
            onClicked: shell.show(shell.homeIndex)
          }
          RuSpineTab {
            text: qsTr("Rooms")
            iconName: "users"
            stacked: true
            selected: shell.currentIndex === shell.roomsIndex
            Layout.fillWidth: true
            onClicked: shell.show(shell.roomsIndex)
          }
          RuSpineTab {
            visible: shell.amq.lobby.active
            text: qsTr("Room")
            iconName: "play"
            stacked: true
            badge: shell.unreadBadge
            selected: shell.currentIndex === shell.lobbyIndex
            Layout.fillWidth: true
            onClicked: shell.show(shell.lobbyIndex)
          }
          RuSpineTab {
            text: qsTr("Friends")
            iconName: "heart"
            stacked: true
            badge: shell.friendsBadge
            badgeColor: shell.friendsBadgeColor
            selected: shell.friendsOpen
            Layout.fillWidth: true
            onClicked: shell.friendsOpen = !shell.friendsOpen
          }
          RuSpineTab {
            text: qsTr("Settings")
            iconName: "settings"
            stacked: true
            selected: shell.currentIndex === shell.settingsIndex
            Layout.fillWidth: true
            onClicked: shell.show(shell.settingsIndex)
          }
        }
      }
    }

    Item {
      visible: !shell.compact
      Layout.preferredWidth: shell.friendsOpen ? shell.friendsWidth : 0
      Layout.fillHeight: true

      Behavior on Layout.preferredWidth { NumberAnimation { duration: Theme.durationPop; easing.type: Easing.OutCubic } }
    }
  }

  FriendsPanel {
    amq: shell.amq
    width: shell.friendsWidth
    anchors.top: parent.top
    anchors.bottom: parent.bottom
    anchors.bottomMargin: bottomBarFrame.visible ? bottomBarFrame.height : 0
    x: shell.friendsOpen ? shell.width - width : shell.width
    visible: x < shell.width
    onCloseRequested: shell.friendsOpen = false
    onJoinRequested: (roomId, roomName, isPrivate, watch) => shell.requestJoin(roomId, roomName, isPrivate, watch)
    onProfileRequested: friendName => profileDialog.show(friendName)

    Behavior on x { NumberAnimation { duration: Theme.durationPop; easing.type: Easing.OutCubic } }
  }

  InviteStack {
    amq: shell.amq
    width: Math.min(380, shell.width - 2 * Theme.space4)
    x: shell.width - width - Theme.space4 - (shell.friendsOpen && !shell.compact ? shell.friendsWidth : 0)
    y: shell.height - height - Theme.space4 - (bottomBarFrame.visible ? bottomBarFrame.height : 0)
  }

  RuNotice {
    visible: shell.amq.noticeTitle.length > 0 || shell.amq.noticeText.length > 0
    kind: "warning"
    title: shell.amq.noticeTitle
    text: shell.amq.noticeText
    width: Math.min(460, shell.width - 2 * Theme.space4)
    x: (shell.width - width) / 2
    y: Theme.space4
    z: 30

    RuButton {
      text: qsTr("OK")
      variant: "ghost"
      onClicked: shell.amq.dismissNotice()
    }
  }

  RuDialog {
    id: leaveDialog
    title: shell.amq.quiz.active ? qsTr("Leave the quiz?") : qsTr("Leave the room?")
    keepText: qsTr("Stay")
    confirmText: qsTr("Leave")
    onConfirmed: {
      shell.amq.lobby.leave()
      shell.show(shell.roomsIndex)
    }
  }

  RoomSettingsDialog {
    id: hostDialog
    amq: shell.amq
  }

  CustomQuizDialog {
    id: customQuizDialog
    amq: shell.amq
  }

  ProfileDialog {
    id: profileDialog
    amq: shell.amq
  }

  RoomPasswordDialog {
    id: passwordDialog

    property int roomId: 0
    property bool watching: false

    verb: watching ? qsTr("Watch") : qsTr("Join")
    onSubmitted: password => {
      if (watching)
        shell.amq.rooms.spectate(roomId, password)
      else
        shell.amq.rooms.join(roomId, password)
    }
  }
}
