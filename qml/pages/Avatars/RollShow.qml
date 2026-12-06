import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// The roll, staged: a ticket charges up in the dark while the server draws, takes the color of the best prize,
// bursts in a flash, then the prizes flip one by one, best last. A tap skips ahead.
Popup {
  id: show

  required property AmqController amq

  // charging, burst, reveal, done
  property string phase: "charging"
  property int amount: 1
  property var rewards: []
  property int shown: 0
  property bool chargedLongEnough: false
  readonly property int bestTier: rewards.reduce((best, reward) => Math.max(best, reward.tier), 0)
  readonly property color glow: Theme.tierColor(rewards.length > 0 ? bestTier : 2)
  readonly property bool compact: width < Theme.compactWidth
  readonly property int columns: rewards.length <= 1 ? 1 : (compact ? 2 : 5)
  readonly property int minimumChargeMs: 1800
  readonly property int revealStepMs: 260
  readonly property int suspenseMs: 650

  signal againRequested(int amount)

  function start(rollAmount) {
    amount = rollAmount
    rewards = []
    shown = 0
    chargedLongEnough = false
    ticket.scale = 1
    flash.opacity = 0
    phase = "charging"
    chargeTimer.restart()
    open()
  }

  // The best prizes come last, as the climax.
  function receive(list) {
    rewards = list.slice().sort((first, second) => first.tier - second.tier)
    tryBurst()
  }

  function tryBurst() {
    if (phase !== "charging" || !chargedLongEnough || rewards.length === 0)
      return
    phase = "burst"
    burst.restart()
  }

  function revealNext() {
    if (shown >= rewards.length) {
      phase = "done"
      return
    }
    shown += 1
    const next = rewards[shown]
    revealTimer.interval = next && next.tier >= 4 ? suspenseMs : revealStepMs
    revealTimer.restart()
  }

  function skip() {
    if (phase === "charging" && rewards.length > 0) {
      chargedLongEnough = true
      tryBurst()
    } else if (phase === "reveal") {
      revealTimer.stop()
      shown = rewards.length
      phase = "done"
    }
  }

  modal: true
  focus: true
  parent: Overlay.overlay
  x: 0
  y: 0
  width: parent ? parent.width : 0
  height: parent ? parent.height : 0
  padding: 0
  closePolicy: Popup.NoAutoClose

  Overlay.modal: Item {}

  enter: Transition {
    NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationPop }
  }
  exit: Transition {
    NumberAnimation { property: "opacity"; to: 0; duration: Theme.durationFast }
  }

  Connections {
    target: show.amq.avatars
    function onRolled(list) { show.receive(list) }
    function onRollingChanged() {
      if (!show.amq.avatars.rolling && show.rewards.length === 0 && show.opened)
        show.close()
    }
  }

  Timer {
    id: chargeTimer
    interval: show.minimumChargeMs
    onTriggered: {
      show.chargedLongEnough = true
      show.tryBurst()
    }
  }
  Timer {
    id: revealTimer
    onTriggered: show.revealNext()
  }

  SequentialAnimation {
    id: burst
    ParallelAnimation {
      NumberAnimation { target: ticket; property: "scale"; to: 1.35; duration: 520; easing.type: Easing.InBack }
      SequentialAnimation {
        loops: 6
        NumberAnimation { target: shaker; property: "x"; to: 7; duration: 40 }
        NumberAnimation { target: shaker; property: "x"; to: -7; duration: 40 }
      }
    }
    NumberAnimation { target: shaker; property: "x"; to: 0; duration: 30 }
    ParallelAnimation {
      NumberAnimation { target: flash; property: "opacity"; to: 1; duration: 110 }
      NumberAnimation { target: ticket; property: "scale"; to: 4; duration: 160; easing.type: Easing.InQuad }
    }
    ScriptAction {
      script: {
        show.phase = "reveal"
        show.shown = 0
        revealTimer.interval = show.revealStepMs
        revealTimer.restart()
      }
    }
    NumberAnimation { target: flash; property: "opacity"; to: 0; duration: 600; easing.type: Easing.OutQuad }
  }

  background: Rectangle {
    gradient: Gradient {
      GradientStop { position: 0; color: Theme.gachaDeep }
      GradientStop { position: 1; color: Theme.gachaNight }
    }

    Repeater {
      model: 36

      delegate: Rectangle {
        required property int index
        readonly property real seed: Math.abs(Math.sin(index * 12.9898) * 43758.5453) % 1

        x: (index * 0.618034 % 1) * parent.width
        y: seed * parent.height
        width: 2 + (index % 3)
        height: width
        radius: width / 2
        color: index % 4 === 0 ? show.glow : "#FFFFFF"
        opacity: 0.2

        SequentialAnimation on opacity {
          running: show.opened
          loops: Animation.Infinite
          PauseAnimation { duration: (index * 137) % 1200 }
          NumberAnimation { to: 0.9; duration: 900; easing.type: Easing.InOutSine }
          NumberAnimation { to: 0.15; duration: 900; easing.type: Easing.InOutSine }
        }
      }
    }
  }

  contentItem: Item {
    TapHandler {
      onTapped: show.skip()
    }

    Item {
      id: shaker
      width: parent.width
      height: parent.height
      visible: show.phase === "charging" || show.phase === "burst"

      // Light rays turning behind the ticket.
      Item {
        id: rays
        anchors.centerIn: parent
        width: Math.max(show.width, show.height) * 1.2
        height: width
        opacity: show.rewards.length > 0 ? 0.55 : 0.3

        Behavior on opacity { NumberAnimation { duration: 400 } }

        RotationAnimation on rotation {
          running: shaker.visible
          from: 0
          to: 360
          duration: show.rewards.length > 0 ? 6000 : 14000
          loops: Animation.Infinite
        }

        Repeater {
          model: 12

          delegate: Rectangle {
            required property int index
            x: rays.width / 2 - width / 2
            y: 0
            width: rays.width * 0.035
            height: rays.height / 2
            color: show.glow
            opacity: 0.35
            transformOrigin: Item.Bottom
            rotation: index * 30
            antialiasing: true

            Behavior on color { ColorAnimation { duration: 500 } }
          }
        }
      }

      // Rings pulsing out of the ticket.
      Repeater {
        model: 3

        delegate: Rectangle {
          id: ring
          required property int index
          anchors.centerIn: parent
          width: 200
          height: 200
          radius: width / 2
          color: "transparent"
          border.width: 4
          border.color: show.glow
          opacity: 0

          Behavior on border.color { ColorAnimation { duration: 500 } }

          SequentialAnimation {
            running: shaker.visible
            loops: Animation.Infinite
            PauseAnimation { duration: ring.index * 450 }
            ParallelAnimation {
              NumberAnimation { target: ring; property: "scale"; from: 0.5; to: 2.6; duration: 1350; easing.type: Easing.OutCubic }
              NumberAnimation { target: ring; property: "opacity"; from: 0.9; to: 0; duration: 1350 }
            }
          }
        }
      }

      Item {
        id: ticket
        anchors.centerIn: parent
        width: 190
        height: 190

        SequentialAnimation on anchors.verticalCenterOffset {
          running: show.phase === "charging"
          loops: Animation.Infinite
          NumberAnimation { from: -8; to: 8; duration: 900; easing.type: Easing.InOutSine }
          NumberAnimation { from: 8; to: -8; duration: 900; easing.type: Easing.InOutSine }
        }
        SequentialAnimation on rotation {
          running: show.phase === "charging"
          loops: Animation.Infinite
          NumberAnimation { from: -6; to: 6; duration: 700; easing.type: Easing.InOutSine }
          NumberAnimation { from: 6; to: -6; duration: 700; easing.type: Easing.InOutSine }
        }

        RuPicture {
          anchors.fill: parent
          source: Cdn.ticket(show.rewards.length > 0 ? Math.max(1, show.bestTier) : 2, 250)
          size: 190
        }
      }

      RuText {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: ticket.bottom
        anchors.topMargin: Theme.space6
        text: qsTr("Tap to skip")
        kind: "label"
        color: "#FFFFFF"
        opacity: show.rewards.length > 0 ? 0.8 : 0
      }
    }

    GridLayout {
      id: results
      visible: show.phase === "reveal" || show.phase === "done"
      anchors.centerIn: parent
      anchors.verticalCenterOffset: -Theme.space6
      columns: show.columns
      columnSpacing: show.compact ? Theme.space2 : Theme.space4
      rowSpacing: columnSpacing

      readonly property int rows: Math.ceil(show.rewards.length / show.columns)
      readonly property real cardWidth: show.rewards.length <= 1
          ? Math.min(260, show.width * 0.6)
          : Math.min(170, (show.width - 2 * Theme.space4 - (show.columns - 1) * columnSpacing) / show.columns,
                     ((show.height - Theme.safeTop - Theme.safeBottom - 160) / rows - rowSpacing) / 1.4)

      Repeater {
        model: show.rewards

        delegate: RewardCard {
          required property var modelData
          required property int index
          reward: modelData
          revealed: index < show.shown
          Layout.preferredWidth: results.cardWidth
          Layout.preferredHeight: results.cardWidth * 1.4
        }
      }
    }

    RowLayout {
      visible: show.phase === "done"
      anchors.horizontalCenter: parent.horizontalCenter
      anchors.bottom: parent.bottom
      anchors.bottomMargin: Theme.safeBottom + Theme.space5
      spacing: Theme.space3

      RuButton {
        text: qsTr("Close")
        onClicked: show.close()
      }
      RuButton {
        text: qsTr("Roll again")
        variant: "primary"
        iconName: "refresh"
        enabled: !show.amq.avatars.rolling && show.amq.avatars.tickets >= 0
                 && show.amq.avatars.canRoll(show.amount, 0)
        onClicked: show.againRequested(show.amount)
      }
    }

    Rectangle {
      id: flash
      anchors.fill: parent
      color: "#FFFFFF"
      opacity: 0
    }
  }
}
