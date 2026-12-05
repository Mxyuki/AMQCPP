import QtQuick
import QtQuick.Layouts
import Amq

// The room you are in: its lobby until the game starts, then the quiz, then the lobby again.
Item {
  id: room

  required property AmqController amq

  signal profileRequested(string name)
  signal settingsRequested

  Binding {
    target: room.amq.lobby
    property: "chatVisible"
    value: room.visible && room.amq.lobby.active && (room.amq.quiz.active ? quizPage.chatShown : lobbyPage.chatShown)
  }

  StackLayout {
    anchors.fill: parent
    currentIndex: room.amq.quiz.active ? 1 : 0

    LobbyPage {
      id: lobbyPage
      amq: room.amq
      onProfileRequested: name => room.profileRequested(name)
      onSettingsRequested: room.settingsRequested()
    }
    QuizPage {
      id: quizPage
      amq: room.amq
    }
  }
}
