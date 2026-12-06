import QtQuick
import QtQuick.Layouts
import Amq

// Big games seat the players in groups: the screen shows one group at a time, the player's own first. One tap
// switches between it and group 1, where the leaders play; the arrows go through the others.
RowLayout {
  id: bar

  required property AmqController amq

  readonly property var quiz: amq.quiz
  readonly property bool ownShown: quiz.selfGroup > 0 && quiz.viewedGroup === quiz.selfGroup
  readonly property bool canToggle: quiz.selfGroup > 1

  spacing: Theme.space2

  RuButton {
    iconName: "chevron-left"
    iconOnly: true
    accessibleName: qsTr("Previous group")
    enabled: bar.quiz.viewedGroup > 1
    onClicked: bar.quiz.viewGroup(bar.quiz.viewedGroup - 1)
  }
  ColumnLayout {
    spacing: 0
    Layout.fillWidth: true

    RuText {
      text: qsTr("Group %1/%2").arg(bar.quiz.viewedGroup).arg(bar.quiz.groupCount)
      kind: "label"
      horizontalAlignment: Text.AlignHCenter
      Layout.fillWidth: true
    }
    RuText {
      visible: bar.ownShown
      text: qsTr("Your group")
      kind: "meta"
      horizontalAlignment: Text.AlignHCenter
      Layout.fillWidth: true
    }
  }
  RuButton {
    iconName: "chevron-right"
    iconOnly: true
    accessibleName: qsTr("Next group")
    enabled: bar.quiz.viewedGroup < bar.quiz.groupCount
    onClicked: bar.quiz.viewGroup(bar.quiz.viewedGroup + 1)
  }
  RuButton {
    visible: bar.canToggle
    text: bar.ownShown ? qsTr("Group 1") : qsTr("My group")
    variant: "secondary"
    onClicked: bar.quiz.viewGroup(bar.ownShown ? 1 : bar.quiz.selfGroup)
  }
}
