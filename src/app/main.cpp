#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>

#include "AmqController.h"
#include "AppLanguage.h"
#include "CachedNetworkAccessManager.h"
#include "SystemInsets.h"

namespace {

constexpr int ExitMissingConfig = 2;
constexpr int ScreenshotDelayMs = 8000;
constexpr auto FontDirectory = ":/qt/qml/Amq/assets/fonts";
constexpr auto VaultFileName = "accounts.vault";
constexpr auto ControlsStyle = "Basic";
constexpr auto AppIcon = ":/qt/qml/Amq/assets/app/icon.png";

QJsonObject readAccountConfig(const QString &path) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly))
    return {};
  return QJsonDocument::fromJson(file.readAll()).object().value("amq").toObject();
}

void registerFonts() {
  const QDir directory(QString::fromLatin1(FontDirectory));
  for (const QString &file : directory.entryList({QStringLiteral("*.ttf")}))
    QFontDatabase::addApplicationFont(directory.filePath(file));
}

QString defaultVaultPath() {
  return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
      .filePath(QString::fromLatin1(VaultFileName));
}

QSize parseSize(const QString &text) {
  const QStringList parts = text.split('x');
  return parts.size() == 2 ? QSize(parts[0].toInt(), parts[1].toInt()) : QSize();
}

}  // namespace

int main(int argc, char *argv[]) {
  QGuiApplication app(argc, argv);
  app.setApplicationName(QStringLiteral("AMQ Client"));
  app.setApplicationVersion(QStringLiteral(AMQ_VERSION));
  app.setWindowIcon(QIcon(QString::fromLatin1(AppIcon)));
  QQuickStyle::setStyle(QString::fromLatin1(ControlsStyle));
  registerFonts();

  QCommandLineParser parser;
  parser.addHelpOption();
  QCommandLineOption configOption("config", "Sign in with the account in this JSON file and echo events to stdout.", "file");
  QCommandLineOption quitAfterOption("quit-after", "Quit after this many seconds.", "seconds");
  QCommandLineOption screenshotOption("screenshot", "Save a screenshot of the window to this file after 8 seconds.", "file");
  QCommandLineOption vaultOption("vault-file", "Where saved accounts are stored.", "file", defaultVaultPath());
  QCommandLineOption replayOption("replay", "Show the signed-in app from recorded server events in this JSON file, without connecting.", "file");
  QCommandLineOption sizeOption("size", "Initial window size, for example 390x844.", "WxH");
  QCommandLineOption languageOption("language", "Speak this language for this run (en, fr, ja).", "code");
  parser.addOptions({configOption, quitAfterOption, screenshotOption, vaultOption, sizeOption, replayOption,
                     languageOption});
  parser.process(app);

  if (parser.isSet(replayOption))
    QStandardPaths::setTestModeEnabled(true);
  AppLanguage::instance()->load(parser.value(languageOption));

  AmqController controller(parser.value(vaultOption));
  SystemInsets::attach();
  CachedNetworkAccessManagerFactory networkFactory;
  QQmlApplicationEngine engine;
  AppLanguage::instance()->attach(&engine);
  engine.setNetworkAccessManagerFactory(&networkFactory);
  engine.setInitialProperties({{"amq", QVariant::fromValue(&controller)}});
  engine.loadFromModule("Amq", "Main");
  if (engine.rootObjects().isEmpty())
    return EXIT_FAILURE;

  if (const QSize size = parseSize(parser.value(sizeOption)); size.isValid()) {
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    window->resize(size);
  }

  if (parser.isSet(replayOption))
    controller.replay(parser.value(replayOption));
  else
    controller.updates()->check();

  if (parser.isSet(configOption)) {
    const QJsonObject account = readAccountConfig(parser.value(configOption));
    if (account.isEmpty())
      return ExitMissingConfig;
    controller.setEchoToConsole(true);
    controller.signInWithServer(account.value("url").toString(), account.value("username").toString(),
                      account.value("password").toString());
  }
  if (parser.isSet(quitAfterOption))
    QTimer::singleShot(parser.value(quitAfterOption).toInt() * 1000, &app, &QCoreApplication::quit);

  if (parser.isSet(screenshotOption)) {
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    QTimer::singleShot(ScreenshotDelayMs, window, [window, path = parser.value(screenshotOption)] {
      window->grabWindow().save(path);
    });
  }

  return app.exec();
}
