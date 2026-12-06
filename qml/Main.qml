import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// On Windows the system keeps the frame, its caption buttons and its snapping, drawn over the Ruruka title bar;
// other desktops get a frameless window with the app's own buttons; a phone has the system frame.
ApplicationWindow {
  id: window

  required property AmqController amq

  readonly property bool framed: !Theme.touch
  readonly property bool systemCaption: framed && Qt.platform.os === "windows"
  readonly property real keyboardShelter: page.item && page.item.keyboardShelter ? page.item.keyboardShelter : 0

  width: 1100
  height: 740
  minimumWidth: 320
  minimumHeight: 480
  visible: true
  title: qsTr("AMQ Client")
  color: Theme.milk
  // On a phone the window spans the whole screen on every Android version, so the keyboard never resizes it: the
  // paddings follow the keyboard frame by frame instead.
  flags: {
    if (!framed)
      return Qt.Window | Qt.ExpandedClientAreaHint
    if (systemCaption)
      return Qt.Window | Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint
    return Qt.Window | Qt.FramelessWindowHint
  }
  // Measured by the app itself: Qt's own keyboard padding misbehaves on some phones (Samsung).
  topPadding: SystemInsets.top
  leftPadding: SystemInsets.left
  rightPadding: SystemInsets.right
  // The keyboard slides over the page's bottom bar before it pushes the content up.
  bottomPadding: Math.max(SystemInsets.bottom, SystemInsets.keyboard - keyboardShelter)
  // The phone's back button closes the window unless the page has somewhere to go back to.
  onClosing: close => {
    if (Theme.touch && page.item && page.item.goBack && page.item.goBack())
      close.accepted = false
  }

  RuDotGrid {
    anchors.fill: parent
  }

  ColumnLayout {
    anchors.fill: parent
    spacing: 0

    RuTitleBar {
      visible: window.framed
      title: window.title
      systemCaption: window.systemCaption
      Layout.fillWidth: true
    }
    Loader {
      id: page
      sourceComponent: window.amq.connected ? appShell : signInPage
      Layout.fillWidth: true
      Layout.fillHeight: true
    }
  }

  Loader {
    active: window.framed && !window.systemCaption
    anchors.fill: parent
    sourceComponent: RuWindowEdges {}
  }
  Rectangle {
    visible: window.framed && !window.systemCaption && window.visibility === Window.Windowed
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
