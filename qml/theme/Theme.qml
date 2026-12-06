pragma Singleton
import QtQuick
import Amq

// Ruruka-UI tokens (Ruruka-UI/tokens/tokens.json). Components read values from here and never hard-code them.
QtObject {
  id: theme

  property string mode: "system"
  readonly property bool dark: mode === "dark" || (mode === "system" && Application.styleHints.colorScheme === Qt.Dark)

  // A team color for text: the same hue, adjusted so it stays readable on the page of the current theme.
  function readable(color) {
    return dark ? Qt.lighter(color, 1.1) : Qt.darker(color, 1.9)
  }

  function pick(light, darkValue) {
    return dark ? darkValue : light
  }

  readonly property color milk: pick("#FBF7EF", "#1B1520")
  readonly property color paper: pick("#FFFFFF", "#282030")
  readonly property color collar: pick("#EEE7DA", "#352B3D")
  readonly property color sunken: pick("#F4EEF6", "#211A27")
  readonly property color mauve: pick("#D9C6E2", "#45324F")
  readonly property color mauveSoft: pick("#73D9C6E2", "#428C68A0")
  readonly property color lilac: pick("#A98BC4", "#8A6CAB")
  readonly property color plum: pick("#5E3F61", "#6E4A72")
  readonly property color ink: pick("#2B1E30", "#09060B")
  readonly property color star: pick("#F4C542", "#80610F")
  readonly property color blond: pick("#F6E3A8", "#5B4822")
  readonly property color strawberry: pick("#F28BA8", "#8C3A58")
  readonly property color thread: pick("#D8433B", "#E0574F")
  readonly property color sky: pick("#8FCBE6", "#2E6280")

  readonly property color textMain: pick("#2B1E30", "#F2E9F5")
  readonly property color textSoft: pick("#5E3F61", "#D4BDE3")
  readonly property color textFaint: pick("#76667C", "#A593AD")
  readonly property color success: pick("#277A50", "#5FC792")
  readonly property color warning: pick("#9A5C0D", "#E6A552")
  readonly property color danger: pick("#B8322B", "#F0706A")
  readonly property color focus: pick("#2878A8", "#6FB6DC")

  readonly property color line: pick("#1F2B1E30", "#1AF2E9F5")
  readonly property color lineStrong: pick("#4D2B1E30", "#3DF2E9F5")
  readonly property color overlay: pick("#732B1E30", "#99050307")
  readonly property color dot: pick("#52A98BC4", "#24A98BC4")
  readonly property color ruledLine: pick("#8C8FCBE6", "#4D5496BE")
  readonly property color marginLine: pick("#B3F28BA8", "#8CC56D90")
  readonly property color tapeStrawberry: pick("#B8F28BA8", "#B3C56D90")
  readonly property color tapeSky: pick("#C78FCBE6", "#B35496BE")
  readonly property color tapeStar: pick("#B8F4C542", "#B3B8A05A")
  readonly property color scoopStrawberry: pick("#FFB3CF", "#C56D90")
  readonly property color scoopMint: pick("#A8ECD0", "#4F9F82")
  // AMQ's ticket tiers, indexed by tier: none, common, rare, epic, legendary.
  readonly property var tierColors: ["#B9A9C2", "#EFE0CD", "#66ABFF", "#A352BC", "#EDA55A"]

  // The night sky of the roll show, the same in both modes.
  readonly property color gachaDeep: "#140B22"
  readonly property color gachaNight: "#2A1B3D"

  function tierColor(tier) {
    return tierColors[tier >= 0 && tier < tierColors.length ? tier : 0]
  }

  readonly property string fontTitle: "Mochiy Pop One"
  // The bundled Nunito files are static cuts of the variable font and register under this family name.
  readonly property string fontText: "Nunito ExtraLight"
  readonly property string fontHand: "Patrick Hand"
  readonly property string fontFile: "Courier Prime"

  readonly property int sizeXs: 12
  readonly property int sizeSm: 14
  readonly property int sizeMd: 15
  readonly property int sizeLg: 19
  readonly property int sizeXl: 25
  readonly property int size2xl: 36
  readonly property int sizeHand: 18
  readonly property int sizeNote: 20

  readonly property int space1: 4
  readonly property int space2: 8
  readonly property int space3: 12
  readonly property int space4: 16
  readonly property int space5: 24
  readonly property int space6: 32
  readonly property int space7: 48

  readonly property int radiusSmall: 8
  readonly property int radiusSticker: 14
  readonly property int radiusLarge: 20
  readonly property int radiusPageSpine: 6
  readonly property int radiusPageEdge: 16
  readonly property int radiusPill: 999

  readonly property real outline: 2
  readonly property real outlineThin: 1.5
  readonly property int shadowSmall: 2
  readonly property int shadow: 3
  readonly property int shadowLarge: 5

  readonly property url assets: Qt.resolvedUrl("../../assets/")

  readonly property bool touch: Qt.platform.os === "android" || Qt.platform.os === "ios"
  // What the phone's bars and keyboard cover: popups, drawn over the whole window, keep clear of it.
  readonly property real safeTop: SystemInsets.top
  readonly property real safeBottom: Math.max(SystemInsets.bottom, SystemInsets.keyboard)
  readonly property int hitTarget: touch ? 48 : 36
  readonly property int compactWidth: 720
  readonly property int titleBarHeight: 38

  readonly property int durationFast: 160
  readonly property int durationPop: 350
  readonly property real springOvershoot: 1.56

  readonly property var textStyles: ({
    display: {family: fontTitle, size: size2xl, weight: Font.Normal, color: textMain, lineHeight: 1.0},
    title: {family: fontTitle, size: sizeXl, weight: Font.Normal, color: textMain, lineHeight: 1.0},
    heading: {family: fontText, size: sizeLg, weight: Font.ExtraBold, color: textMain, lineHeight: 1.0},
    body: {family: fontText, size: sizeMd, weight: Font.DemiBold, color: textMain, lineHeight: 1.5},
    label: {family: fontText, size: sizeSm, weight: Font.ExtraBold, color: textMain, lineHeight: 1.0},
    note: {family: fontHand, size: sizeNote, weight: Font.Normal, color: textSoft, lineHeight: 1.2},
    field: {family: fontHand, size: sizeHand, weight: Font.Normal, color: textSoft, lineHeight: 1.2},
    meta: {family: fontText, size: sizeXs, weight: Font.DemiBold, color: textFaint, lineHeight: 1.4},
    mono: {family: fontFile, size: sizeSm, weight: Font.Normal, color: textSoft, lineHeight: 1.4}
  })
}
