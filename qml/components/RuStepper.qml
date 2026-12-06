import QtQuick
import QtQuick.Layouts
import Amq

// A number with minus and plus buttons: easier to hit on a phone than a slider, and exact.
RowLayout {
  id: stepper

  property string label
  property int value: 0
  property int from: 0
  property int to: 100
  property int step: 1
  property string suffix
  // Shown in place of the lowest value when it means "no limit".
  property string fromText

  signal moved

  function change(delta) {
    const next = Math.max(from, Math.min(to, value + delta * step))
    if (next === value)
      return
    value = next
    moved()
  }

  spacing: Theme.space3

  RuText {
    text: stepper.label
    kind: "body"
    font.pixelSize: Theme.sizeSm
    Layout.fillWidth: true
  }
  RuButton {
    iconOnly: true
    iconName: "minus"
    accessibleName: qsTr("Less %1").arg(stepper.label)
    enabled: stepper.value > stepper.from
    onClicked: stepper.change(-1)
  }
  RuText {
    text: stepper.fromText.length > 0 && stepper.value === stepper.from ? stepper.fromText
                                                                       : stepper.value + stepper.suffix
    kind: "mono"
    font.pixelSize: Theme.sizeMd
    horizontalAlignment: Text.AlignHCenter
    wrapMode: Text.NoWrap
    Layout.preferredWidth: 52
    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("%1: %2").arg(stepper.label).arg(text)
  }
  RuButton {
    iconOnly: true
    iconName: "plus"
    accessibleName: qsTr("More %1").arg(stepper.label)
    enabled: stepper.value < stepper.to
    onClicked: stepper.change(1)
  }
}
