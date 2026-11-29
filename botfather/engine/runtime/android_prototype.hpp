#ifndef ANDROID_PROTOTYPE_H
#define ANDROID_PROTOTYPE_H
#define ANDROID_PROTOTYPE_DOCS \
    QString("https://botfather.io/docs/apiref/android/")

#include <QImage>
#include <QPoint>
#include <QRect>
#include <QSize>

#include "../android/adb_wrapper.hpp"
#include "abstract_prototype.hpp"

class AndroidPrototype : public AbstractPrototype {
    Q_OBJECT
    Q_PROPERTY(QString serial_number READ getSerialNumber)
    Q_PROPERTY(QSize size READ getSize)
    Q_PROPERTY(QRect rect READ getRect)

   public:
    static QScriptValue constructor(QScriptContext* context,
                                    QScriptEngine* engine);
    explicit AndroidPrototype(QObject* parent = nullptr);

    Q_INVOKABLE QString getSerialNumber() const;

    Q_INVOKABLE QRect getRect() const;

    Q_INVOKABLE QSize getSize() const;

    Q_INVOKABLE QImage takeScreenshot();

    Q_INVOKABLE bool isConnected();

    Q_INVOKABLE QScriptValue listPackages();

    Q_INVOKABLE bool openApp(const QString& package);

    Q_INVOKABLE bool sendTap(const QPoint& location);

    Q_INVOKABLE bool sendSwipe(const QPoint& start, const QPoint& end,
                               int duration_in_ms = 500);

    Q_INVOKABLE bool sendEvent(const QString& input_device, int type, int code,
                               int value);

    // https://developer.android.com/reference/android/view/KeyEvent.html
    Q_INVOKABLE bool sendKeyEvent(const QString& key_event_code);

    Q_INVOKABLE bool sendTextInput(const QString& text);

    Q_INVOKABLE QString toString() const;

   private:
    // The ADB wrapper is stateless, so all Android objects of a script can
    // share it.
    AdbWrapper* adb;
};

#endif  // ANDROID_PROTOTYPE_H
