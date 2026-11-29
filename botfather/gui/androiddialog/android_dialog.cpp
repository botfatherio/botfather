#include "android_dialog.hpp"

#include <QMessageBox>
#include <QPushButton>
#include <QTableWidgetItem>
#include <QTimer>

#include "../../engine/android/adb_wrapper.hpp"
#include "ui_android_dialog.h"

AndroidDialog::AndroidDialog(QWidget* parent)
    : QDialog(parent), ui(new Ui::AndroidDialog) {
    ui->setupUi(this);
    ui->attached_devices->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);
    QPushButton* refresh_button =
        ui->button_box->addButton("Refresh", QDialogButtonBox::ActionRole);

    connect(refresh_button, SIGNAL(clicked()), this,
            SLOT(refreshListOfDevicesAttached()));
    connect(ui->button_box, &QDialogButtonBox::accepted, this,
            &QDialog::accept);
    connect(ui->button_box, &QDialogButtonBox::rejected, this,
            &QDialog::reject);
    connect(ui->attached_devices, &QTableWidget::cellDoubleClicked, this,
            &QDialog::accept);
}

AndroidDialog::~AndroidDialog() { delete ui; }

QString AndroidDialog::selectedSerialNumber() const {
    QList<QTableWidgetItem*> selected = ui->attached_devices->selectedItems();
    if (selected.isEmpty()) {
        return QString();
    }
    QTableWidgetItem* item = ui->attached_devices->item(selected[0]->row(), 0);
    return item ? item->text() : QString();
}

void AndroidDialog::setSelectedSerialNumber(const QString& serial_number) {
    m_preselected_serial_number = serial_number;
    selectRowBySerialNumber(serial_number);
}

void AndroidDialog::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    QTimer::singleShot(0, this, &AndroidDialog::refreshListOfDevicesAttached);
}

void AndroidDialog::selectRowBySerialNumber(const QString& serial_number) {
    ui->attached_devices->clearSelection();
    const auto items =
        ui->attached_devices->findItems(serial_number, Qt::MatchExactly);
    for (QTableWidgetItem* item : items) {
        if (item->column() == 0) {
            ui->attached_devices->selectRow(item->row());
            return;
        }
    }
}

void AndroidDialog::refreshListOfDevicesAttached() {
    ui->attached_devices->clearContents();
    ui->attached_devices->setRowCount(0);

    QString adb_binary = AdbWrapper::preferredAdbBinary();
    AdbWrapper adb(this, adb_binary);
    adb.startAdbServer();

    QVector<AdbDeviceInfo> devices;
    if (!adb.queryForDevices(devices)) {
        QString message(
            "Can't use ADB.\nBotfather was unable to use the Android Debug "
            "Bridge.\n"
            "Please check the Botfather Android settings and make sure you've "
            "set the correct path to your ADB executable.\n"
            "The path we tried to use: " +
            adb_binary);
        QMessageBox::warning(this, "Can't use ADB", message);
        return;
    }

    if (devices.isEmpty()) {
        QString message(
            "No devices attached!\n"
            "If your are using a real Android device make sure it's properly "
            "connected to your computer via USB.\n"
            "Also make sure Developer Option are enabled on your device and "
            "you gave your computer permission to control it.\n"
            "If your are using an emulator make sure that it automatically "
            "connects to the Android Debug Bridge.");
        QMessageBox::information(this, "No devices attached", message);
        return;
    }

    for (AdbDeviceInfo device : devices) {
        ui->attached_devices->insertRow(ui->attached_devices->rowCount());

        QTableWidgetItem* serial_number_item =
            new QTableWidgetItem(device.getSerialNumber());
        ui->attached_devices->setItem(ui->attached_devices->rowCount() - 1, 0,
                                      serial_number_item);

        QTableWidgetItem* product_item =
            new QTableWidgetItem(device.getProduct());
        ui->attached_devices->setItem(ui->attached_devices->rowCount() - 1, 1,
                                      product_item);

        QTableWidgetItem* model_item = new QTableWidgetItem(device.getModel());
        ui->attached_devices->setItem(ui->attached_devices->rowCount() - 1, 2,
                                      model_item);
    }

    selectRowBySerialNumber(m_preselected_serial_number);
}
