import QtQuick
import Amq

// An inked groove that fills with star yellow; without a known total a short stripe sweeps through it.
Rectangle {
  id: bar

  property real value: 0
  property bool indeterminate: false
  readonly property real stripeShare: 0.3
  readonly property int sweepMs: 1100

  implicitHeight: 14
  radius: height / 2
  color: Theme.sunken
  border.width: Theme.outlineThin
  border.color: Theme.ink
  clip: true

  Rectangle {
    id: fill
    height: parent.height
    radius: parent.radius
    width: bar.indeterminate ? bar.width * bar.stripeShare : Math.max(height, bar.value * bar.width)
    color: Theme.star
    border.width: Theme.outlineThin
    border.color: Theme.ink

    Behavior on width {
      enabled: !bar.indeterminate
      NumberAnimation { duration: Theme.durationFast }
    }
    NumberAnimation on x {
      running: bar.indeterminate && bar.visible
      loops: Animation.Infinite
      from: -fill.width
      to: bar.width
      duration: bar.sweepMs
    }
  }
}
