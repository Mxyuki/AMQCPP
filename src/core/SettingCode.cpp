#include "SettingCode.h"

#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStringView>

#include "HostSettings.h"

namespace {

// AMQ's schemas, extracted from its settingSerilizer.js; each is a list of [name, type or sub-schema] in code order.
constexpr auto SchemasResource = ":/amqcore/setting-codes.json";
constexpr auto AllYearsKey = "allYears";
constexpr auto VintageKey = "vintage";
constexpr int VersionWidth = 1;
constexpr int SmallWidth = 1;
constexpr int BigWidth = 2;
constexpr int LargeWidth = 3;

enum class Format {
  SmallInt,
  BigInt,
  LargeInt,
  Boolean,
  PairSmallInt,
  PairBigInt,
  PairLargeInt,
  QuadBoolean,
  NineBoolean,
  TenBoolean,
  VintageList,
  TagList,
  LargeTagList,
  Unknown
};

Format formatNamed(const QString &name) {
  static const QHash<QString, Format> formats{{"SMALL_INT", Format::SmallInt},
                                              {"BIG_INT", Format::BigInt},
                                              {"LARGE_INT", Format::LargeInt},
                                              {"BOOLEAN", Format::Boolean},
                                              {"PAIR_SMALL_INT", Format::PairSmallInt},
                                              {"PAIR_BIG_INT", Format::PairBigInt},
                                              {"PAIR_LARGE_INT", Format::PairLargeInt},
                                              {"QUAD_BOOLEAN", Format::QuadBoolean},
                                              {"NINE_BOOLEAN", Format::NineBoolean},
                                              {"TEN_BOOLEAN", Format::TenBoolean},
                                              {"ARRAY_VINTAGE_SET", Format::VintageList},
                                              {"ARRAY_TAG_GENRE_ENTRY", Format::TagList},
                                              {"ARRAY_TAG_GENRE_ENTRY_LARGE", Format::LargeTagList}};
  return formats.value(name, Format::Unknown);
}

int booleanCount(Format format) {
  switch (format) {
    case Format::QuadBoolean: return 4;
    case Format::NineBoolean: return 9;
    case Format::TenBoolean: return 10;
    default: return 0;
  }
}

struct Schema {
  int base = 0;
  QChar delimiter;
  int maxLength = 0;
  QJsonArray fields;
};

struct Schemas {
  int newest = 0;
  int versionBase = 0;
  QHash<int, Schema> versions;
};

const Schemas &schemas() {
  static const Schemas loaded = [] {
    Schemas result;
    QFile file(QString::fromLatin1(SchemasResource));
    if (!file.open(QIODevice::ReadOnly))
      return result;
    const QJsonObject json = QJsonDocument::fromJson(file.readAll()).object();
    result.newest = json.value("newest").toInt();
    result.versionBase = json.value("versionBase").toInt();
    const QJsonObject versions = json.value("versions").toObject();
    for (auto it = versions.begin(); it != versions.end(); ++it) {
      const QJsonObject info = it.value().toObject();
      result.versions.insert(it.key().toInt(), {info.value("base").toInt(), info.value("delimiter").toString().front(),
                                                info.value("maxLength").toInt(), info.value("schema").toArray()});
    }
    return result;
  }();
  return loaded;
}

// The vintage every code marks with "all years" rather than spelling out.
QJsonObject allYearsVintage() {
  const QJsonObject period{{"years", QJsonArray{HostSettings::FirstYear, HostSettings::lastYear()}},
                           {"seasons", QJsonArray{0, HostSettings::LastSeason}}};
  return {{"standardValue", period}, {"advancedValueList", QJsonArray()}};
}

class Writer {
public:
  Writer(int base, QChar delimiter) : m_base(base), m_delimiter(delimiter) {}

  bool ok() const { return m_ok; }
  QString text() const { return m_text; }

  void integer(int value, int width) {
    const QString digits = QString::number(value, m_base);
    if (value < 0 || digits.size() > width) {
      m_ok = false;
      return;
    }
    m_text += digits.rightJustified(width, QLatin1Char('0'));
  }

  void boolean(bool value) { m_text += value ? QLatin1Char('1') : QLatin1Char('0'); }

  void pair(const QJsonValue &value, int width) {
    const QJsonArray pair = value.toArray();
    integer(pair.at(0).toInt(), width);
    integer(pair.at(1).toInt(), width);
  }

  void value(Format format, const QJsonValue &value) {
    switch (format) {
      case Format::SmallInt: integer(value.toInt(), SmallWidth); break;
      case Format::BigInt: integer(value.toInt(), BigWidth); break;
      case Format::LargeInt: integer(value.toInt(), LargeWidth); break;
      case Format::Boolean: boolean(value.toBool()); break;
      case Format::PairSmallInt: pair(value, SmallWidth); break;
      case Format::PairBigInt: pair(value, BigWidth); break;
      case Format::PairLargeInt: pair(value, LargeWidth); break;
      case Format::QuadBoolean:
      case Format::NineBoolean:
      case Format::TenBoolean: booleans(value.toArray(), booleanCount(format)); break;
      case Format::VintageList:
        for (const QJsonValue &period : value.toArray()) {
          pair(period.toObject().value("years"), LargeWidth);
          pair(period.toObject().value("seasons"), SmallWidth);
        }
        m_text += m_delimiter;
        break;
      case Format::TagList:
      case Format::LargeTagList:
        for (const QJsonValue &entry : value.toArray()) {
          integer(entry.toObject().value("id").toInt(), format == Format::TagList ? BigWidth : LargeWidth);
          integer(entry.toObject().value("state").toInt(), SmallWidth);
        }
        m_text += m_delimiter;
        break;
      case Format::Unknown: m_ok = false; break;
    }
  }

  // "allYears" is no setting of its own: the code writes it before the vintage it stands for.
  void object(const QJsonArray &fields, const QJsonObject &values) {
    for (const QJsonValue &fieldValue : fields) {
      const QJsonArray field = fieldValue.toArray();
      const QString name = field.at(0).toString();
      if (name == QLatin1String(AllYearsKey))
        continue;
      if (name == QLatin1String(VintageKey))
        boolean(values.value(name).toObject() == allYearsVintage());
      if (field.at(1).isArray())
        object(field.at(1).toArray(), values.value(name).toObject());
      else
        value(formatNamed(field.at(1).toString()), values.value(name));
    }
  }

private:
  void booleans(const QJsonArray &values, int count) {
    if (values.size() != count) {
      m_ok = false;
      return;
    }
    for (const QJsonValue &value : values)
      boolean(value.toBool());
  }

  int m_base;
  QChar m_delimiter;
  QString m_text;
  bool m_ok = true;
};

class Reader {
public:
  Reader(QStringView text, int base, QChar delimiter) : m_rest(text), m_base(base), m_delimiter(delimiter) {}

  bool ok() const { return m_ok; }

  int integer(int width) {
    if (m_rest.size() < width) {
      m_ok = false;
      return 0;
    }
    bool parsed = false;
    const int value = m_rest.first(width).toInt(&parsed, m_base);
    m_rest = m_rest.sliced(width);
    m_ok = m_ok && parsed;
    return value;
  }

  bool boolean() { return integer(1) == 1; }

  QJsonArray pair(int width) {
    const int first = integer(width);
    return {first, integer(width)};
  }

  QJsonValue value(Format format) {
    if (m_rest.isEmpty())
      m_ok = false;
    switch (format) {
      case Format::SmallInt: return integer(SmallWidth);
      case Format::BigInt: return integer(BigWidth);
      case Format::LargeInt: return integer(LargeWidth);
      case Format::Boolean: return boolean();
      case Format::PairSmallInt: return pair(SmallWidth);
      case Format::PairBigInt: return pair(BigWidth);
      case Format::PairLargeInt: return pair(LargeWidth);
      case Format::QuadBoolean:
      case Format::NineBoolean:
      case Format::TenBoolean: return booleans(booleanCount(format));
      case Format::VintageList: return list([this] {
          const QJsonArray years = pair(LargeWidth);
          return QJsonObject{{"years", years}, {"seasons", pair(SmallWidth)}};
        });
      case Format::TagList:
      case Format::LargeTagList: return list([this, format] {
          const int id = integer(format == Format::TagList ? BigWidth : LargeWidth);
          return QJsonObject{{"id", id}, {"state", integer(SmallWidth)}};
        });
      case Format::Unknown: break;
    }
    m_ok = false;
    return {};
  }

  QJsonObject object(const QJsonArray &fields) {
    QJsonObject values;
    for (const QJsonValue &fieldValue : fields) {
      const QJsonArray field = fieldValue.toArray();
      const QString name = field.at(0).toString();
      values.insert(name, field.at(1).isArray() ? QJsonValue(object(field.at(1).toArray()))
                                                : value(formatNamed(field.at(1).toString())));
      if (!m_ok)
        break;
    }
    return values;
  }

private:
  QJsonArray booleans(int count) {
    QJsonArray values;
    for (int index = 0; index < count; ++index)
      values.append(boolean());
    return values;
  }

  template <typename ReadEntry>
  QJsonArray list(ReadEntry readEntry) {
    QJsonArray entries;
    while (m_ok && !m_rest.isEmpty() && m_rest.front() != m_delimiter)
      entries.append(readEntry());
    if (m_rest.isEmpty())
      m_ok = false;
    else
      m_rest = m_rest.sliced(1);
    return entries;
  }

  QStringView m_rest;
  int m_base;
  QChar m_delimiter;
  bool m_ok = true;
};

void setNested(QJsonObject &settings, const char *group, const char *key, const QJsonValue &value) {
  QJsonObject object = settings.value(QLatin1String(group)).toObject();
  object.insert(QLatin1String(key), value);
  settings.insert(QLatin1String(group), object);
}

// What AMQ changes when it reads a code of an older version; settings a version lacked take the defaults later.
void upgrade(QJsonObject &settings, int version) {
  if (version < 4) {
    setNested(settings, "modifiers", "rebroadcastSongs", true);
    setNested(settings, "modifiers", "dubSongs", true);
  }
  if (version < 7 && settings.value("watchedDistribution").toInt() == 2)
    settings.insert("watchedDistribution", 3);
  if (version < 14 && settings.value("scoreType").toInt() > 1)
    settings.insert("scoreType", settings.value("scoreType").toInt() + 1);
  if (version < 17) {
    const QJsonObject levels = settings.value("songDifficulity").toObject().value("standardValue").toObject();
    QJsonObject upgraded = levels;
    if (levels.value("easy").toBool())
      upgraded.insert("beginner", true);
    if (levels.value("hard").toBool())
      upgraded.insert("expert", true);
    setNested(settings, "songDifficulity", "standardValue", upgraded);
  }
  if (version < 18 && settings.value("songPool").toInt() > 2)
    settings.insert("songPool", 2);
  if (version < 20) {
    const int mode = version < 19 ? 1 : settings.value("guessMode").toInt();
    settings.insert("guessMode", QJsonObject{{"song", mode == 1}, {"tinyVideo", mode == 2}, {"blurVideo", mode == 3}});
  }
}

// The defaults with what the code holds on top, key for key; what no version of AMQ's settings knows is dropped.
QJsonObject overlaid(QJsonObject defaults, const QJsonObject &values) {
  for (auto it = defaults.begin(); it != defaults.end(); ++it) {
    if (!values.contains(it.key()))
      continue;
    const QJsonValue value = values.value(it.key());
    it.value() = it.value().isObject() && value.isObject() ? overlaid(it.value().toObject(), value.toObject())
                                                           : value;
  }
  return defaults;
}

}  // namespace

namespace SettingCode {

QString encode(const QJsonObject &settings) {
  const Schemas &all = schemas();
  const auto schema = all.versions.constFind(all.newest);
  if (schema == all.versions.constEnd())
    return {};
  Writer writer(schema->base, schema->delimiter);
  Writer version(all.versionBase, schema->delimiter);
  version.integer(all.newest, VersionWidth);
  writer.object(schema->fields, settings);
  const QString code = version.text() + writer.text();
  return writer.ok() && version.ok() && code.size() <= schema->maxLength ? code : QString();
}

std::optional<QJsonObject> decode(const QString &code) {
  const Schemas &all = schemas();
  const QString trimmed = code.trimmed();
  if (trimmed.isEmpty())
    return std::nullopt;
  Reader versionReader(QStringView(trimmed).first(VersionWidth), all.versionBase, QChar());
  const int version = versionReader.integer(VersionWidth);
  const auto schema = all.versions.constFind(version);
  if (!versionReader.ok() || schema == all.versions.constEnd())
    return std::nullopt;

  Reader reader(QStringView(trimmed).sliced(VersionWidth), schema->base, schema->delimiter);
  QJsonObject settings = reader.object(schema->fields);
  if (!reader.ok())
    return std::nullopt;
  upgrade(settings, version);
  QJsonObject vintage = settings.value(QLatin1String(VintageKey)).toObject();
  const bool allYears = vintage.take(QLatin1String(AllYearsKey)).toBool();
  settings.insert(QLatin1String(VintageKey), allYears ? allYearsVintage() : vintage);
  return overlaid(HostSettings::defaults().toJson(), settings);
}

}  // namespace SettingCode
