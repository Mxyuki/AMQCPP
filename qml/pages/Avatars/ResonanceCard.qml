import QtQuick
import QtQuick.Layouts
import Amq

// The resonance system's pity counter: the target skin, the points gathered, and how far it still is in rolls and
// in levels, with tokens shown smaller beside.
RuSurface {
  id: card

  required property AmqController amq

  readonly property var resonance: amq.avatars.resonance
  readonly property bool hasTarget: resonance.hasTarget === true

  signal targetPicked(int avatarId, int colorId)

  implicitHeight: row.implicitHeight + 2 * Theme.space4
  fill: Theme.paper

  RowLayout {
    id: row
    anchors.fill: parent
    anchors.margins: Theme.space4
    spacing: Theme.space4

    Rectangle {
      Layout.preferredWidth: 112
      Layout.preferredHeight: 140
      Layout.alignment: Qt.AlignTop
      radius: Theme.radiusSmall
      color: Theme.sunken
      border.width: Theme.outline
      border.color: card.hasTarget ? Theme.tierColor(card.resonance.tier) : Theme.lineStrong
      clip: true

      Image {
        anchors.fill: parent
        anchors.margins: Theme.outline
        visible: card.hasTarget
        source: card.hasTarget ? card.resonance.background : ""
        sourceSize.width: width * 2
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
      }
      AvatarFigure {
        anchors.fill: parent
        anchors.margins: Theme.outline
        visible: card.hasTarget
        source: card.hasTarget ? card.resonance.picture : ""
        sizeModifier: card.hasTarget ? card.resonance.sizeModifier : 0
      }
      RuIcon {
        visible: !card.hasTarget
        anchors.centerIn: parent
        name: "star"
        size: 36
        color: Theme.textFaint
      }
      MouseArea {
        anchors.fill: parent
        enabled: card.hasTarget
        cursorShape: Qt.PointingHandCursor
        onClicked: card.targetPicked(card.resonance.avatarId, card.resonance.colorId)
      }
    }

    ColumnLayout {
      spacing: Theme.space2
      Layout.fillWidth: true
      Layout.alignment: Qt.AlignTop

      RuText {
        text: qsTr("Resonance")
        kind: "title"
        Layout.fillWidth: true
      }
      RuText {
        text: card.hasTarget ? card.resonance.title + " · " + card.resonance.colorName : qsTr("No target")
        kind: "label"
        elide: Text.ElideRight
        singleLine: true
        wrapMode: Text.NoWrap
        Layout.fillWidth: true
      }
      RuProgress {
        value: card.hasTarget ? Math.min(1, card.resonance.points / Math.max(1, card.resonance.target))
                              : card.resonance.points / card.resonance.limit
        Layout.fillWidth: true
      }
      RuText {
        text: card.hasTarget ? qsTr("%1 / %2 points").arg(card.resonance.points).arg(card.resonance.target)
                             : qsTr("%1 / %2 points, extra lost").arg(card.resonance.points)
                                                                 .arg(card.resonance.limit)
        kind: "meta"
        Layout.fillWidth: true
      }
      RuText {
        visible: !card.hasTarget
        text: qsTr("Target an epic skin.")
        kind: "note"
        Layout.fillWidth: true
      }

      GridLayout {
        visible: card.hasTarget
        columns: 2
        columnSpacing: Theme.space4
        rowSpacing: Theme.space1
        Layout.fillWidth: true

        ResonanceFigure {
          value: qsTr("%n roll(s)", "", card.resonance.rolls || 0)
          detail: qsTr("%n with tokens", "", card.resonance.tokenRolls || 0)
          Layout.fillWidth: true
        }
        ResonanceFigure {
          value: (card.resonance.levels || 0) === 0 ? qsTr("Enough tickets")
                                                    : qsTr("%n level(s)", "", card.resonance.levels || 0)
          detail: qsTr("%n with tokens", "", card.resonance.tokenLevels || 0)
          Layout.fillWidth: true
        }
      }
    }
  }
}
