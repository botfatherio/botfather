#include "android_prototype.hpp"

#include "../android/android_device.hpp"
#include "image_prototype.hpp"

#define THIS_ANDROID_DEVICE() qscriptvalue_cast<AndroidDevice>(thisObject())

AndroidPrototype::AndroidPrototype(QObject* parent)
    : AbstractPrototype(parent),
      adb(new AdbWrapper(this, AdbWrapper::preferredAdbBinary())) {}

QScriptValue AndroidPrototype::constructor(QScriptContext* context,
                                           QScriptEngine* engine) {
    // new Android(serial_number)
    if (context->argumentCount() == 1) {
        QScriptValue argument = context->argument(0);
        if (!argument.isString() || argument.toString().isEmpty()) {
            return context->throwError(QScriptContext::TypeError,
                                       "The Android devices serial number must "
                                       "be a non-empty string.");
        }

        // Make sure the ADB server is running before the device is used.
        AdbWrapper(nullptr, AdbWrapper::preferredAdbBinary()).startAdbServer();

        return engine->toScriptValue(AndroidDevice(argument.toString()));
    }

    NO_MATCHING_CTOR("Android", ANDROID_PROTOTYPE_DOCS)
}

QString AndroidPrototype::getSerialNumber() const {
    return THIS_ANDROID_DEVICE().serialNumber();
}

QRect AndroidPrototype::getRect() const {
    return QRect(QPoint(0, 0), getSize());
}

QSize AndroidPrototype::getSize() const {
    QImage qimage;
    adb->takeScreenshot(THIS_ANDROID_DEVICE().serialNumber(), qimage);
    return qimage.size();
}

QImage AndroidPrototype::takeScreenshot() {
    QImage qimage;
    adb->takeScreenshot(THIS_ANDROID_DEVICE().serialNumber(), qimage);
    engine()->reportAdditionalMemoryCost(ImageSizeInBytes(qimage));
    return qimage;
}

bool AndroidPrototype::isConnected() {
    QString serial_number = THIS_ANDROID_DEVICE().serialNumber();
    QVector<AdbDeviceInfo> devices;
    adb->queryForDevices(devices);
    for (const AdbDeviceInfo& device : devices) {
        if (device.getSerialNumber() == serial_number) {
            return device.connected();
        }
    }
    return false;
}

QScriptValue AndroidPrototype::listPackages() {
    QVector<QString> packages;
    if (!adb->listPackages(THIS_ANDROID_DEVICE().serialNumber(), packages)) {
        // Listing the packages failed. A empty list will be returned.
    }
    return qScriptValueFromSequence(engine(), packages);
}

bool AndroidPrototype::openApp(const QString& package) {
    return adb->startApp(THIS_ANDROID_DEVICE().serialNumber(), package);
}

bool AndroidPrototype::sendTap(const QPoint& location) {
    return adb->sendTap(THIS_ANDROID_DEVICE().serialNumber(), location.x(),
                        location.y());
}

bool AndroidPrototype::sendSwipe(const QPoint& start, const QPoint& end,
                                 int duration_in_ms) {
    if (duration_in_ms < 0) {
        context()->throwError(QScriptContext::RangeError,
                              "Duration must be positive.");
        return false;
    }
    return adb->sendSwipe(THIS_ANDROID_DEVICE().serialNumber(), start.x(),
                          start.y(), end.x(), end.y(), duration_in_ms);
}

bool AndroidPrototype::sendEvent(const QString& input_device, int type,
                                 int code, int value) {
    return adb->sendEvent(THIS_ANDROID_DEVICE().serialNumber(), input_device,
                          type, code, value);
}

bool AndroidPrototype::sendKeyEvent(const QString& key_event_code) {
    return adb->sendKeyEvent(THIS_ANDROID_DEVICE().serialNumber(),
                             key_event_code);
}

bool AndroidPrototype::sendTextInput(const QString& text) {
    return adb->sendTextInput(THIS_ANDROID_DEVICE().serialNumber(), text);
}

QString AndroidPrototype::toString() const {
    return QString("Android(serial_number: %1)")
        .arg(THIS_ANDROID_DEVICE().serialNumber());
}
