import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window
import Amq

// Desktop draws its own Ruruka title bar; on a phone the system already provides the frame.
ApplicationWindow {
  id: window

  required property AmqController amq

  readonly property bool framed: !Theme.touch
  // Android may report the keyboard in physical pixels, reports it empty or hidden for a moment while focus moves
  // between fields, and may already have shrunk the window for it: the inset is the part of the window it covers.
  readonly property rect keyboard: Qt.inputMethod.keyboardRectangle
  readonly property real keyboardScale: keyboard.y + keyboard.height > Screen.height * 1.3
      ? Screen.devicePixelRatio : 1
  readonly property int keyboardSettleMs: 200
  property real keyboardInset: 0

  function updateKeyboardInset() {
    if (!Theme.touch)
      return
    if (!Qt.inputMethod.visible) {
      keyboardHide.restart()
      return
    }
    keyboardHide.stop()
    if (keyboard.height <= 0)
      return
    keyboardInset = Math.max(0, Math.min(keyboard.height / keyboardScale, height - keyboard.y / keyboardScale))
  }

  width: 1100
  height: 740
  minimumWidth: 320
  minimumHeight: 480
  visible: true
  title: qsTr("AMQ Client")
  color: Theme.milk
  flags: framed ? (Qt.Window | Qt.FramelessWindowHint) : Qt.Window

  onHeightChanged: updateKeyboardInset()

  Connections {
    target: Qt.inputMethod
    function onVisibleChanged() {
      window.updateKeyboardInset()
    }
    function onKeyboardRectangleChanged() {
      window.updateKeyboardInset()
    }
  }
  Timer {
    id: keyboardHide
    interval: window.keyboardSettleMs
    onTriggered: window.keyboardInset = 0
  }

  RuDotGrid {
    anchors.fill: parent
  }

  ColumnLayout {
    anchors.fill: parent
    anchors.bottomMargin: window.keyboardInset
    spacing: 0

    RuTitleBar {
      visible: window.framed
      title: window.title
      Layout.fillWidth: true
    }
    Loader {
      sourceComponent: window.amq.connected ? appShell : signInPage
      Layout.fillWidth: true
      Layout.fillHeight: true
    }
  }

  Loader {
    active: window.framed
    anchors.fill: parent
    sourceComponent: RuWindowEdges {}
  }
  Rectangle {
    visible: window.framed && window.visibility === Window.Windowed
    anchors.fill: parent
    color: "transparent"
    border.width: Theme.outline
    border.color: Theme.ink
    z: 100
  }

  UpdateDialog {
    updates: window.amq.updates
  }

  Component {
    id: signInPage
    SignInPage {
      amq: window.amq
    }
  }
  Component {
    id: appShell
    AppShell {
      amq: window.amq
    }
  }
}
