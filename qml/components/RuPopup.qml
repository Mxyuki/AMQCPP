import QtQuick
import QtQuick.Controls.Basic

// A drop-down panel under a button. Tapping the button again closes it: pressing outside closes a popup before the
// button's click arrives, so toggle() ignores a click that comes right after a close.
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

  closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
  onClosed: closedAt = Date.now()
}
