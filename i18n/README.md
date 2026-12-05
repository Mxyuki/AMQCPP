# Translations

Every string the app shows is written in English in the code, inside `qsTr()` (QML) or `tr()` (C++). Qt's
`lupdate` gathers them into one file per language here. The app follows the system language, or the one picked in
Settings > Account > Language, and falls back to English.

Languages: English, French (`amqclient_fr.ts`), Japanese (`amqclient_ja.ts`).

`amqclient_en.ts` only holds the English plural forms ("1 song", "2 songs").

## Adding a language

1. Add its code to `I18N_TRANSLATED_LANGUAGES` in `qt_standard_project_setup` in `CMakeLists.txt`
   (for example `I18N_TRANSLATED_LANGUAGES fr ja de`).
2. Run `cmake --build build --target update_translations`: it creates `i18n/amqclient_de.ts` with every string.
3. Translate it with Qt Linguist (`linguist i18n/amqclient_de.ts`) or any text editor.
4. Add the language to the list in `qml/pages/Settings/LanguageSettings.qml` (its code, and its name written in
   that language), then rebuild.

Run step 2 again after changing strings in the code: it adds the new ones and keeps the existing translations.
Strings left untranslated show in English.
