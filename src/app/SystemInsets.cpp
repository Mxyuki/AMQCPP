#include "SystemInsets.h"

#include <QGuiApplication>
#include <QQmlEngine>
#include <QScreen>

#ifdef Q_OS_ANDROID
#include <QJniEnvironment>
#include <QJniObject>
#endif

namespace {

#ifdef Q_OS_ANDROID
constexpr auto ActivityClass = "io/github/mxyuki/amqclient/AmqActivity";

// Called by the activity on Android's UI thread: the values are handed to the Qt thread.
void insetsChanged(JNIEnv *, jclass, jint top, jint left, jint right, jint bottom, jint keyboard) {
  QMetaObject::invokeMethod(
      SystemInsets::instance(),
      [=] { SystemInsets::instance()->update(top, left, right, bottom, keyboard); }, Qt::QueuedConnection);
}

void registerNatives() {
  const JNINativeMethod methods[] = {
      {"insetsChanged", "(IIIII)V", reinterpret_cast<void *>(insetsChanged)}};
  QJniEnvironment().registerNativeMethods(ActivityClass, methods, std::size(methods));
  QJniObject::callStaticMethod<void>(ActivityClass, "attach");
}
#endif

}  // namespace

SystemInsets *SystemInsets::instance() {
  static SystemInsets *insets = [] {
    auto *created = new SystemInsets;
    created->setParent(qApp);
    return created;
  }();
  return insets;
}

void SystemInsets::attach() {
#ifdef Q_OS_ANDROID
  // Created here, on the Qt thread, before Android can call back from its own thread.
  instance();
  registerNatives();
#endif
}

SystemInsets *SystemInsets::create(QQmlEngine *, QJSEngine *) {
  QQmlEngine::setObjectOwnership(instance(), QQmlEngine::CppOwnership);
  return instance();
}

void SystemInsets::showKeyboard() const {
#ifdef Q_OS_ANDROID
  QJniObject::callStaticMethod<void>(ActivityClass, "showKeyboard");
#endif
}

void SystemInsets::update(int top, int left, int right, int bottom, int keyboard) {
  const qreal ratio = qApp->primaryScreen()->devicePixelRatio();
  m_top = top / ratio;
  m_left = left / ratio;
  m_right = right / ratio;
  m_bottom = bottom / ratio;
  m_keyboard = keyboard / ratio;
  emit changed();
}
