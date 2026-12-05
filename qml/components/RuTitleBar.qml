import QtQuick
import QtQuick.Layouts
import Amq

// The desktop window's own title bar: drag to move, double-click to maximize, buttons on the right.
Rectangle {
  id: bar

  property string title

  readonly property var window: Window.window
  readonly property bool maximized: window.visibility === Window.Maximized

  function toggleMaximized() {
    if (maximized)
      window.showNormal()
    else
      window.showMaximized()
  }

  implicitHeight: Theme.titleBarHeight
  color: Theme.mauve

  Item {
    anchors.fill: parent

    DragHandler {
      target: null
      onActiveChanged: if (active) bar.window.startSystemMove()
    }
    TapHandler {
      onDoubleTapped: bar.toggleMaximized()
    }
  }

  RowLayout {
    anchors.fill: parent
    anchors.leftMargin: Theme.space3
    spacing: Theme.space2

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
