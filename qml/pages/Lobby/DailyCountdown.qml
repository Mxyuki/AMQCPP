import QtQuick
import Amq

// The time left before a ranked or themed game starts: the server starts it, nobody presses ready.
RuText {
  id: countdown

  property date target

  property double now: Date.now()

  readonly property int secondsLeft: Math.max(0, Math.floor((target.getTime() - now) / 1000))

  function pad(value) {
    return value < 10 ? "0" + value : "" + value
  }

  text: {
    const hours = Math.floor(secondsLeft / 3600)
    const minutes = Math.floor(secondsLeft % 3600 / 60)
    const clock = (hours > 0 ? hours + ":" + pad(minutes) : minutes) + ":" + pad(secondsLeft % 60)
    return qsTr("Starts in %1").arg(clock)
  }
  kind: "heading"
  horizontalAlignment: Text.AlignHCenter

  Timer {
    interval: 1000
    repeat: true
    running: countdown.visible
    triggeredOnStart: true
    onTriggered: countdown.now = Date.now()
  }
}
