import QtQuick
import QtQuick.Controls.Basic
import Amq

// A drop-down panel under a button. Tapping the button again closes it: pressing outside closes a popup before
// the button's click arrives, so toggle() ignores a click that comes right after a close. The margins keep it
// inside the window, shrunk when it is too tall: its content then scrolls (RuPopupBody).
Popup {
  id: popup

  readonly property int reopenGuardMs: 250
  property double closedAt: 0

  function toggle() {
    if (opened)
      close()
    else if (Date.now() - closedAt > reopenGuardMs)
      open()
  }

  margins: Theme.space3
  topMargin: Theme.safeTop + Theme.space3
  bottomMargin: Theme.safeBottom + Theme.space3
  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
  onClosed: closedAt = Date.now()
}
