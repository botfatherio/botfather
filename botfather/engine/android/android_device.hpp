#ifndef BFP_ENGINE_ANDROID_ANDROID_DEVICE_H
#define BFP_ENGINE_ANDROID_ANDROID_DEVICE_H

#include <QMetaType>
#include <QString>

class AndroidDevice {
   public:
    AndroidDevice() {}
    explicit AndroidDevice(const QString& serial_number)
        : m_serial_number(serial_number) {}

    QString serialNumber() const { return m_serial_number; }

   private:
    QString m_serial_number;
};

Q_DECLARE_METATYPE(AndroidDevice)
Q_DECLARE_METATYPE(AndroidDevice*)

#endif  // BFP_ENGINE_ANDROID_ANDROID_DEVICE_H
