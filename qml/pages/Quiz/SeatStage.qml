import QtQuick
import QtQuick.Layouts
import Amq

// The players as full avatars on a big screen, a page of up to eight at a time; a team never splits across pages.
ColumnLayout {
  id: stage

  required property var quiz

  readonly property int count: Math.max(1, quiz.seats.count)
  readonly property real seatAspect: 1.4
  readonly property int maxSeatWidth: 260
  // One row or two, whichever gives the bigger seats.
  readonly property int columns: seatWidthFor(count) >= seatWidthFor(Math.ceil(count / 2)) ? count
                                                                                       : Math.ceil(count / 2)
  readonly property real seatWidth: seatWidthFor(columns)

  function seatWidthFor(columnCount) {
    const rowCount = Math.ceil(count / columnCount)
    const byWidth = (seatArea.width - (columnCount - 1) * Theme.space2 - Theme.shadowSmall) / columnCount
    const byHeight = (seatArea.height - (rowCount - 1) * Theme.space2 - Theme.shadowSmall) / rowCount / seatAspect
    return Math.max(0, Math.min(maxSeatWidth, byWidth, byHeight))
  }

  spacing: Theme.space2

  RowLayout {
    visible: stage.quiz.seatPageCount > 1
    spacing: Theme.space2
    Layout.alignment: Qt.AlignHCenter

    RuButton {
      iconOnly: true
      iconName: "chevron-left"
      variant: "ghost"
      accessibleName: qsTr("Previous page")
      enabled: stage.quiz.seatPage > 0
      onClicked: stage.quiz.showSeatPage(stage.quiz.seatPage - 1)
    }
    RuText {
      text: qsTr("Page %1/%2").arg(stage.quiz.seatPage + 1).arg(stage.quiz.seatPageCount)
      kind: "label"
      wrapMode: Text.NoWrap
    }
    RuButton {
      iconOnly: true
      iconName: "chevron-right"
      variant: "ghost"
      accessibleName: qsTr("Next page")
      enabled: stage.quiz.seatPage < stage.quiz.seatPageCount - 1
      onClicked: stage.quiz.showSeatPage(stage.quiz.seatPage + 1)
    }
  }

  Item {
    id: seatArea
    Layout.fillWidth: true
    Layout.fillHeight: true

    Grid {
      anchors.horizontalCenter: parent.horizontalCenter
      anchors.bottom: parent.bottom
      columns: stage.columns
      spacing: Theme.space2

      Repeater {
        model: stage.quiz.seats

        delegate: AvatarSeat {
          required property int index
          width: stage.seatWidth
          height: stage.seatWidth * stage.seatAspect
          livesMode: stage.quiz.livesMode
          maxLives: stage.quiz.maxLives
          animate: DisplaySettings.animateAvatars
          phase: index
        }
      }
    }
  }
}
