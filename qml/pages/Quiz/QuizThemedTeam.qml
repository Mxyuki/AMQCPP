import QtQuick
import QtQuick.Layouts
import Amq

// The themed team during the quiz: its code to share, or a button to make one.
RowLayout {
  id: row

  required property AmqController amq

  readonly property var quiz: amq.quiz
  readonly property bool hasTeam: quiz.themedTeamCode.length > 0

  spacing: Theme.space2

  RuText {
    text: row.hasTeam ? qsTr("Team %1").arg(row.quiz.themedTeamCode) : qsTr("No team")
    kind: "label"
    elide: Text.ElideRight
    maximumLineCount: 1
    Layout.fillWidth: true
  }
  RuButton {
    visible: row.hasTeam
    iconName: "link"
    iconOnly: true
    accessibleName: qsTr("Copy code")
    onClicked: row.amq.copyText(row.quiz.themedTeamCode)
  }
  RuButton {
    visible: row.hasTeam
    text: row.quiz.themedTeamPublic ? qsTr("Public") : qsTr("Private")
    enabled: row.quiz.themedTeamHost
    onClicked: row.quiz.toggleThemedTeamPublic()
  }
  RuButton {
    visible: !row.hasTeam
    text: qsTr("New team")
    iconName: "plus"
    onClicked: row.quiz.setUpThemedTeam()
  }
}
