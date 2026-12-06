import QtQuick
import QtQuick.Layouts
import Amq

// AMQ's finer settings: exact song counts, difficulty and popularity in percent, a random guess time, where songs
// start, release periods, scores and anime types. Song selection, song types, difficulty and guess time follow the
// basic tab until they are edited here: editing one marks it advanced, editing the basic tab clears the mark.
ColumnLayout {
  id: advanced

  required property int songCount

  readonly property var seasonNames: [qsTr("Winter"), qsTr("Spring"), qsTr("Summer"), qsTr("Fall")]
  readonly property var sampleNames: [qsTr("Start"), qsTr("Middle"), qsTr("End"), qsTr("Random")]
  readonly property int randomSampleIndex: 3

  property bool selectionAdvanced: false
  property bool typesAdvanced: false
  property bool difficultyAdvanced: false
  property bool guessRandom: false
  property var periods: []
  property var years: []

  component Note: RuText {
    kind: "meta"
    Layout.fillWidth: true
  }
  component Problem: RuText {
    visible: text.length > 0
    kind: "meta"
    color: Theme.danger
    font.weight: Font.ExtraBold
    Layout.fillWidth: true
  }
  component Count: RuStepper {
    from: 0
    to: advanced.songCount
    Layout.fillWidth: true
  }

  function apply(values) {
    selectionAdvanced = values.selectionAdvanced
    typesAdvanced = values.typesAdvanced
    difficultyAdvanced = values.difficultyAdvanced
    guessRandom = values.guessRandom
    follow(values)
    difficultyFrom.value = values.difficultyFrom
    difficultyTo.value = values.difficultyTo
    popularityFrom.value = values.popularityFrom
    popularityTo.value = values.popularityTo
    guessFrom.value = values.guessFrom
    guessTo.value = values.guessTo
    sampleTabs.currentIndex = values.samplePointRandom ? randomSampleIndex : values.samplePoint - 1
    sampleFrom.value = values.sampleFrom
    sampleTo.value = values.sampleTo
    const list = []
    for (let year = values.lastYear; year >= values.firstYear; --year)
      list.push({text: String(year)})
    years = list
    yearFrom.currentIndex = values.lastYear - values.yearFrom
    yearTo.currentIndex = values.lastYear - values.yearTo
    seasonFrom.currentIndex = values.seasonFrom
    seasonTo.currentIndex = values.seasonTo
    periods = values.periods
    animeScoreFrom.value = values.animeScoreFrom
    animeScoreTo.value = values.animeScoreTo
    playerScoreFrom.value = values.playerScoreFrom
    playerScoreTo.value = values.playerScoreTo
    tvCheck.checked = values.tv
    movieCheck.checked = values.movie
    ovaCheck.checked = values.ova
    onaCheck.checked = values.ona
    specialCheck.checked = values.special
    showErrors({})
  }

  // The counts the basic tab stands for, on the parts that still follow it.
  function follow(values) {
    if (!selectionAdvanced) {
      watched.value = values.watchedCount
      unwatched.value = values.unwatchedCount
      randomWatched.value = values.randomWatchedCount
    }
    if (!typesAdvanced) {
      openings.value = values.openingCount
      endings.value = values.endingCount
      inserts.value = values.insertCount
      randomTypes.value = values.randomTypeCount
    }
  }

  function collect() {
    return {
      selectionAdvanced: selectionAdvanced,
      watchedCount: watched.value,
      unwatchedCount: unwatched.value,
      randomWatchedCount: randomWatched.value,
      typesAdvanced: typesAdvanced,
      openingCount: openings.value,
      endingCount: endings.value,
      insertCount: inserts.value,
      randomTypeCount: randomTypes.value,
      difficultyAdvanced: difficultyAdvanced,
      difficultyFrom: difficultyFrom.value,
      difficultyTo: difficultyTo.value,
      popularityFrom: popularityFrom.value,
      popularityTo: popularityTo.value,
      guessRandom: guessRandom,
      guessFrom: guessFrom.value,
      guessTo: guessTo.value,
      samplePoint: Math.min(sampleTabs.currentIndex, randomSampleIndex - 1) + 1,
      samplePointRandom: sampleTabs.currentIndex === randomSampleIndex,
      sampleFrom: sampleFrom.value,
      sampleTo: sampleTo.value,
      yearFrom: Number(years[yearFrom.currentIndex].text),
      yearTo: Number(years[yearTo.currentIndex].text),
      seasonFrom: seasonFrom.currentIndex,
      seasonTo: seasonTo.currentIndex,
      periods: periods,
      animeScoreFrom: animeScoreFrom.value,
      animeScoreTo: animeScoreTo.value,
      playerScoreFrom: playerScoreFrom.value,
      playerScoreTo: playerScoreTo.value,
      tv: tvCheck.checked,
      movie: movieCheck.checked,
      ova: ovaCheck.checked,
      ona: onaCheck.checked,
      special: specialCheck.checked
    }
  }

  function showErrors(errors) {
    selectionError.text = errors.selectionCounts || ""
    typesError.text = errors.typeCounts || ""
    animeTypesError.text = errors.animeTypes || ""
  }

  function addPeriod() {
    const values = collect()
    periods = periods.concat([{yearFrom: Math.min(values.yearFrom, values.yearTo),
                               yearTo: Math.max(values.yearFrom, values.yearTo),
                               seasonFrom: values.seasonFrom, seasonTo: values.seasonTo}])
  }

  function removePeriod(index) {
    const list = periods.slice()
    list.splice(index, 1)
    periods = list
  }

  function periodText(period) {
    return qsTr("%1 %2 – %3 %4").arg(seasonNames[period.seasonFrom]).arg(period.yearFrom)
                                .arg(seasonNames[period.seasonTo]).arg(period.yearTo)
  }

  spacing: Theme.space3

  SettingsGroup {
    title: qsTr("Song selection")
    Layout.fillWidth: true

    Note {
      text: advanced.selectionAdvanced
            ? qsTr("%1/%2 songs").arg(watched.value + unwatched.value + randomWatched.value).arg(advanced.songCount)
            : qsTr("Follows the basic tab.")
    }
    Count {
      id: watched
      label: qsTr("Watched")
      onMoved: advanced.selectionAdvanced = true
    }
    Count {
      id: unwatched
      label: qsTr("Unwatched")
      onMoved: advanced.selectionAdvanced = true
    }
    Count {
      id: randomWatched
      label: qsTr("Random")
      onMoved: advanced.selectionAdvanced = true
    }
    Problem {
      id: selectionError
    }
  }

  SettingsGroup {
    title: qsTr("Song types")
    Layout.fillWidth: true

    Note {
      text: advanced.typesAdvanced
            ? qsTr("%1/%2 songs").arg(openings.value + endings.value + inserts.value + randomTypes.value)
                                 .arg(advanced.songCount)
            : qsTr("Follows the basic tab.")
    }
    Count {
      id: openings
      label: qsTr("Openings")
      onMoved: advanced.typesAdvanced = true
    }
    Count {
      id: endings
      label: qsTr("Endings")
      onMoved: advanced.typesAdvanced = true
    }
    Count {
      id: inserts
      label: qsTr("Inserts")
      onMoved: advanced.typesAdvanced = true
    }
    Count {
      id: randomTypes
      label: qsTr("Random")
      onMoved: advanced.typesAdvanced = true
    }
    Problem {
      id: typesError
    }
  }

  SettingsGroup {
    title: qsTr("Difficulty")
    Layout.fillWidth: true

    Note {
      text: advanced.difficultyAdvanced ? qsTr("Players who guess right, in %.") : qsTr("Follows the basic tab.")
    }
    RuStepper {
      id: difficultyFrom
      label: qsTr("From")
      to: 100
      step: 5
      suffix: "%"
      Layout.fillWidth: true
      onMoved: advanced.difficultyAdvanced = true
    }
    RuStepper {
      id: difficultyTo
      label: qsTr("To")
      to: 100
      step: 5
      suffix: "%"
      Layout.fillWidth: true
      onMoved: advanced.difficultyAdvanced = true
    }
  }

  SettingsGroup {
    title: qsTr("Song popularity")
    Layout.fillWidth: true

    Note {
      text: qsTr("Players who liked it, in %.")
    }
    RuStepper {
      id: popularityFrom
      label: qsTr("From")
      to: 100
      step: 5
      suffix: "%"
      Layout.fillWidth: true
    }
    RuStepper {
      id: popularityTo
      label: qsTr("To")
      to: 100
      step: 5
      suffix: "%"
      Layout.fillWidth: true
    }
  }

  SettingsGroup {
    title: qsTr("Guess time")
    Layout.fillWidth: true

    RuCheck {
      text: qsTr("Random time")
      checked: advanced.guessRandom
      Layout.fillWidth: true
      onToggled: advanced.guessRandom = checked
    }
    RuStepper {
      id: guessFrom
      visible: advanced.guessRandom
      label: qsTr("From")
      from: 1
      to: 60
      suffix: qsTr(" s")
      Layout.fillWidth: true
    }
    RuStepper {
      id: guessTo
      visible: advanced.guessRandom
      label: qsTr("To")
      from: 1
      to: 60
      suffix: qsTr(" s")
      Layout.fillWidth: true
    }
  }

  SettingsGroup {
    title: qsTr("Sample point")
    Layout.fillWidth: true

    RuTabs {
      id: sampleTabs
      model: advanced.sampleNames
      Layout.fillWidth: true
    }
    RuStepper {
      id: sampleFrom
      visible: sampleTabs.currentIndex === advanced.randomSampleIndex
      label: qsTr("From")
      to: 100
      step: 5
      suffix: "%"
      Layout.fillWidth: true
    }
    RuStepper {
      id: sampleTo
      visible: sampleTabs.currentIndex === advanced.randomSampleIndex
      label: qsTr("To")
      to: 100
      step: 5
      suffix: "%"
      Layout.fillWidth: true
    }
  }

  SettingsGroup {
    title: qsTr("Vintage")
    Layout.fillWidth: true

    RowLayout {
      spacing: Theme.space2
      Layout.fillWidth: true

      RuSelect {
        id: yearFrom
        label: qsTr("From")
        model: advanced.years
        Layout.fillWidth: true
      }
      RuSelect {
        id: yearTo
        label: qsTr("To")
        model: advanced.years
        Layout.fillWidth: true
      }
    }
    Note {
      text: qsTr("Seasons, from and to")
    }
    RuTabs {
      id: seasonFrom
      model: advanced.seasonNames
      Layout.fillWidth: true
    }
    RuTabs {
      id: seasonTo
      model: advanced.seasonNames
      Layout.fillWidth: true
    }
    RuButton {
      text: qsTr("Add period")
      iconName: "plus"
      variant: "ghost"
      onClicked: advanced.addPeriod()
    }
    Note {
      visible: advanced.periods.length > 0
      text: qsTr("Only these periods:")
    }
    Flow {
      visible: advanced.periods.length > 0
      spacing: Theme.space2
      Layout.fillWidth: true

      Repeater {
        model: advanced.periods

        delegate: RuButton {
          required property int index
          required property var modelData

          text: advanced.periodText(modelData)
          iconName: "close"
          accessibleName: qsTr("Remove %1").arg(text)
          onClicked: advanced.removePeriod(index)
        }
      }
    }
  }

  SettingsGroup {
    title: qsTr("Anime score")
    Layout.fillWidth: true

    RuStepper {
      id: animeScoreFrom
      label: qsTr("From")
      from: 2
      to: 10
      Layout.fillWidth: true
    }
    RuStepper {
      id: animeScoreTo
      label: qsTr("To")
      from: 2
      to: 10
      Layout.fillWidth: true
    }
  }

  SettingsGroup {
    title: qsTr("Player score")
    Layout.fillWidth: true

    RuStepper {
      id: playerScoreFrom
      label: qsTr("From")
      from: 1
      to: 10
      Layout.fillWidth: true
    }
    RuStepper {
      id: playerScoreTo
      label: qsTr("To")
      from: 1
      to: 10
      Layout.fillWidth: true
    }
  }

  SettingsGroup {
    title: qsTr("Anime types")
    Layout.fillWidth: true

    Flow {
      spacing: Theme.space4
      Layout.fillWidth: true

      RuCheck {
        id: tvCheck
        text: qsTr("TV")
      }
      RuCheck {
        id: movieCheck
        text: qsTr("Movie")
      }
      RuCheck {
        id: ovaCheck
        text: qsTr("OVA")
      }
      RuCheck {
        id: onaCheck
        text: qsTr("ONA")
      }
      RuCheck {
        id: specialCheck
        text: qsTr("Special")
      }
    }
    Problem {
      id: animeTypesError
    }
  }
}
