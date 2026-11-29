#ifndef BFP__GUI__ANDROID_DIALOG_H
#define BFP__GUI__ANDROID_DIALOG_H

#include <QDialog>

namespace Ui {
class AndroidDialog;
}

class AndroidDialog : public QDialog {
    Q_OBJECT

   public:
    explicit AndroidDialog(QWidget *parent = nullptr);
    ~AndroidDialog();

    QString selectedSerialNumber() const;

    void setSelectedSerialNumber(const QString& serial_number);

   public slots:
    void refreshListOfDevicesAttached();

   protected:
    void showEvent(QShowEvent* event) override;

   private:
    void selectRowBySerialNumber(const QString& serial_number);

    Ui::AndroidDialog* ui;
    QString m_preselected_serial_number;
};

#endif  // BFP__GUI__ANDROID_DIALOG_H
