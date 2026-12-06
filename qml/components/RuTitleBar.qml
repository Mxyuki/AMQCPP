import QtQuick
import QtQuick.Layouts
import Amq

// The desktop window's title bar. With systemCaption the system draws the icon, title and buttons over it and
// handles dragging, snapping and maximizing; otherwise the bar does it all itself.
Rectangle {
  id: bar

  property string title
  property bool systemCaption

  readonly property var window: Window.window
  readonly property bool maximized: window.visibility === Window.Maximized
  // The system caption's height, which is where it lets the window be dragged.
  readonly property real captionHeight: SafeArea.margins.top

  function toggleMaximized() {
    if (maximized)
      window.showNormal()
    else
      window.showMaximized()
  }

  implicitHeight: systemCaption && captionHeight > 0 ? captionHeight : Theme.titleBarHeight
  color: Theme.mauve

  Item {
    anchors.fill: parent
    visible: !bar.systemCaption

    DragHandler {
      target: null
      enabled: !bar.systemCaption
      onActiveChanged: if (active) bar.window.startSystemMove()
    }
    TapHandler {
      enabled: !bar.systemCaption
      onDoubleTapped: bar.toggleMaximized()
    }
  }

  RowLayout {
    anchors.fill: parent
    anchors.leftMargin: Theme.space3
    spacing: Theme.space2
    visible: !bar.systemCaption

    AppLogo {
      size: 20
    }
    RuText {
      text: bar.title
      kind: "heading"
      font.pixelSize: Theme.sizeMd
      wrapMode: Text.NoWrap
      Layout.fillWidth: true
    }
    RuWindowButton {
      glyph: "minimize"
      label: qsTr("Minimize")
      Layout.fillHeight: true
      onClicked: bar.window.showMinimized()
    }
    RuWindowButton {
      glyph: bar.maximized ? "restore" : "maximize"
      label: bar.maximized ? qsTr("Restore") : qsTr("Maximize")
      Layout.fillHeight: true
      onClicked: bar.toggleMaximized()
    }
    RuWindowButton {
      glyph: "close"
      label: qsTr("Close")
      Layout.fillHeight: true
      onClicked: bar.window.close()
    }
  }

  Rectangle {
    anchors.bottom: parent.bottom
    width: parent.width
    height: Theme.outline
    color: Theme.ink
  }
}
