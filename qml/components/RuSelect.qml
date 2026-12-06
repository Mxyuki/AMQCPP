import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Amq

// A searchable drop-down for long lists. model is a list of objects; textRole and tagRole pick what to show.
ColumnLayout {
  id: select

  property string label
  property string placeholderText
  property string emptyText: qsTr("No match.")
  property var model: []
  property string textRole: "text"
  property string tagRole
  property int currentIndex: -1
  readonly property var currentItem: currentIndex >= 0 ? model[currentIndex] : null
  readonly property var matches: filterModel(searchField.text)
  readonly property int maxPopupHeight: Overlay.overlay ? Math.min(380, Overlay.overlay.height - 2 * Theme.space3)
                                                       : 380

  signal activated(int index)

  function filterModel(query) {
    const words = query.toLowerCase().split(/\s+/).filter(word => word.length > 0)
    const rows = []
    for (let i = 0; i < model.length; ++i) {
      const tag = tagRole ? model[i][tagRole] : ""
      const text = model[i][textRole]
      if (words.every(word => (text + " " + tag).toLowerCase().includes(word)))
        rows.push({index: i, text: text, tag: tag})
    }
    return rows
  }

  function choose(row) {
    currentIndex = row.index
    popup.close()
    activated(row.index)
  }

  spacing: Theme.space1

  RuText {
    kind: "field"
    text: select.label
    visible: select.label.length > 0
    Layout.fillWidth: true
  }

  RuSurface {
    id: control

    Layout.fillWidth: true
    implicitHeight: Theme.hitTarget + 4
    radius: Theme.radiusSmall
    outlineWidth: Theme.outlineThin
    shadowColor: Theme.focus
    shadowSize: popup.visible || control.activeFocus ? Theme.shadow : 0
    activeFocusOnTab: true
    Accessible.role: Accessible.ComboBox
    Accessible.name: select.label
    Accessible.description: select.currentItem ? select.currentItem[select.textRole] : select.placeholderText
    Keys.onReturnPressed: popup.open()
    Keys.onSpacePressed: popup.open()
    Keys.onDownPressed: popup.open()

    RowLayout {
      anchors.fill: parent
      anchors.leftMargin: 14
      anchors.rightMargin: Theme.space3
      spacing: Theme.space2

      RuText {
        singleLine: true
        text: select.currentItem ? select.currentItem[select.textRole] : select.placeholderText
        color: select.currentItem ? Theme.textMain : Theme.textFaint
        elide: Text.ElideRight
        maximumLineCount: 1
        Layout.fillWidth: true
      }
      RuText {
        visible: select.currentItem !== null && select.tagRole.length > 0
        text: select.currentItem ? select.currentItem[select.tagRole] || "" : ""
        kind: "mono"
        wrapMode: Text.NoWrap
      }
      RuIcon {
        name: "chevron-down"
        color: Theme.textSoft
      }
    }
    MouseArea {
      anchors.fill: parent
      cursorShape: Qt.PointingHandCursor
      onClicked: popup.toggle()
    }
  }

  RuPopup {
    id: popup

    parent: control
    y: control.height + Theme.space2
    width: control.width
    height: Math.min(maxPopupHeight, searchBox.implicitHeight + list.contentHeight + 2 * padding + Theme.space2)
    margins: Theme.space3
    padding: Theme.space2
    onOpened: {
      searchField.text = ""
      list.currentIndex = 0
      searchField.forceActiveFocus()
    }

    background: RuSurface {
      radius: Theme.radiusSticker
    }

    contentItem: ColumnLayout {
      spacing: Theme.space2

      RuSurface {
        id: searchBox
        Layout.fillWidth: true
        implicitHeight: Theme.hitTarget
        radius: Theme.radiusSmall
        outlineWidth: Theme.outlineThin
        shadowSize: 0
        fill: Theme.sunken

        RowLayout {
          anchors.fill: parent
          anchors.leftMargin: Theme.space3
          anchors.rightMargin: Theme.space2
          spacing: Theme.space2

          RuIcon {
            name: "search"
            color: Theme.textSoft
          }
          TextField {
            id: searchField
            Layout.fillWidth: true
            Layout.fillHeight: true
            leftPadding: 0
            background: null
            color: Theme.textMain
            placeholderText: qsTr("Search")
            placeholderTextColor: Theme.textFaint
            selectionColor: Theme.blond
            selectedTextColor: Theme.ink
            font.family: Theme.fontText
            font.pixelSize: Theme.sizeMd
            font.weight: Font.DemiBold
            verticalAlignment: TextInput.AlignVCenter
            Accessible.name: qsTr("Search")
            onTextChanged: list.currentIndex = 0
            Keys.onDownPressed: list.incrementCurrentIndex()
            Keys.onUpPressed: list.decrementCurrentIndex()
            Keys.onReturnPressed: if (list.count > 0) select.choose(select.matches[list.currentIndex])
          }
        }
      }

      ListView {
        id: list
        clip: true
        model: select.matches
        Layout.fillWidth: true
        Layout.fillHeight: true
        ScrollBar.vertical: ScrollBar {}

        delegate: Rectangle {
          id: row

          required property var modelData

          width: ListView.view.width
          height: Theme.hitTarget
          radius: Theme.radiusSmall
          color: ListView.isCurrentItem || rowArea.containsMouse ? Theme.blond : "transparent"

          RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.space3
            anchors.rightMargin: Theme.space3
            spacing: Theme.space2

            RuText {
              text: row.modelData.text
              kind: "label"
              font.pixelSize: Theme.sizeMd
              elide: Text.ElideRight
              maximumLineCount: 1
              Layout.fillWidth: true
            }
            RuText {
              text: row.modelData.tag
              kind: "mono"
              wrapMode: Text.NoWrap
            }
          }
          MouseArea {
            id: rowArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: select.choose(row.modelData)
          }
        }

        RuText {
          anchors.centerIn: parent
          visible: list.count === 0
          text: select.emptyText
          kind: "note"
        }
      }
    }
  }
}
