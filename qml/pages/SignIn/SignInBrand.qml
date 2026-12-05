import QtQuick
import QtQuick.Layouts
import Amq

// The welcome side of the sign-in page. On a phone it shrinks to the wordmark and one line.
ColumnLayout {
  id: brand

  property bool compact: false

  spacing: compact ? Theme.space2 : Theme.space4

  RowLayout {
    spacing: Theme.space2
    Layout.alignment: compact ? Qt.AlignHCenter : Qt.AlignLeft

    AppLogo {
      size: brand.compact ? 30 : 56
    }
    RuText {
      kind: "display"
      text: qsTr("AMQ Client")
      font.pixelSize: compact ? Theme.sizeXl : 52
      wrapMode: Text.NoWrap
    }
  }

  RuText {
    kind: "note"
    text: qsTr("Anime Music Quiz.")
    font.pixelSize: compact ? Theme.sizeHand : 26
    horizontalAlignment: compact ? Text.AlignHCenter : Text.AlignLeft
    Layout.fillWidth: true
    Layout.maximumWidth: 380
    Layout.alignment: compact ? Qt.AlignHCenter : Qt.AlignLeft
  }

  Image {
    visible: !compact
    source: Theme.assets + "stickers/loupe.png"
    sourceSize.width: 320
    fillMode: Image.PreserveAspectFit
    Layout.preferredWidth: 160
    Layout.preferredHeight: 160
    Layout.topMargin: Theme.space4
    rotation: -6
    Accessible.ignored: true
  }
}
