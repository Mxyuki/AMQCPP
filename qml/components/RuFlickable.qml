import QtQuick
import Amq

// A scrolling page that keeps the focused field in view, also when the phone keyboard slides up.
Flickable {
  id: flickable

  property int focusMargin: Theme.space5

  readonly property var window: Window.window

  function revealFocus() {
    const item = window ? window.activeFocusItem : null
    if (!item || !holds(item))
      return
    const top = item.mapToItem(contentItem, 0, 0).y
    const bottom = top + item.height
    const maxY = Math.max(0, contentHeight - height)
    if (top - focusMargin < contentY)
      contentY = Math.max(0, top - focusMargin)
    else if (bottom + focusMargin > contentY + height)
      contentY = Math.min(maxY, bottom + focusMargin - height)
  }

  function holds(item) {
    for (let parent = item; parent; parent = parent.parent) {
      if (parent === contentItem)
        return true
    }
    return false
  }

  boundsBehavior: Flickable.StopAtBounds
  clip: true
  onHeightChanged: revealTimer.restart()

  // Waits for the layout to settle; unlike Qt.callLater it dies with the page, so it never fires on a closed one.
  Timer {
    id: revealTimer
    interval: 0
    onTriggered: flickable.revealFocus()
  }

  Connections {
    target: flickable.window
    function onActiveFocusItemChanged() {
      revealTimer.restart()
    }
  }
  Connections {
    target: Qt.inputMethod
    function onKeyboardRectangleChanged() {
      revealTimer.restart()
    }
  }
}
