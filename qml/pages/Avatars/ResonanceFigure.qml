import QtQuick
import QtQuick.Layouts
import Amq

// One count of the resonance card: the plain figure, the token one smaller under it.
ColumnLayout {
  id: figure

  property string value
  property string detail

  spacing: 0

  RuText {
    text: figure.value
    kind: "heading"
    font.pixelSize: Theme.sizeLg
    Layout.fillWidth: true
  }
  RuText {
    text: figure.detail
    kind: "meta"
    font.pixelSize: Theme.sizeXs
    Layout.fillWidth: true
  }
}
