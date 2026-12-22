#ifndef BLE_ALTIMETER_CLIENT_H
#define BLE_ALTIMETER_CLIENT_H

#include <QObject>
#include <QBluetoothDeviceDiscoveryAgent>
#include <QBluetoothDeviceInfo>
#include <QLowEnergyController>
#include <QLowEnergyService>
#include <QBluetoothUuid>
#include <QString>
#include <QBluetoothAddress>
#include <QMap>

struct AltimeterData {
    QString altitude = QStringLiteral("0.0");
    int signFlag = 0;
    QString delta = QStringLiteral("0.0");
    int timer = 0;
    QString rtkQuality = QStringLiteral("No Fix");
    QString satCount = QStringLiteral("00");
    QString altError = QStringLiteral("0.0");
};


class BleAltimeterClient : public QObject {
    Q_OBJECT

public:
    static BleAltimeterClient& instance();
    explicit BleAltimeterClient(QObject *parent = nullptr);
    ~BleAltimeterClient();

    void startScanning();
    void stopScanning();
    void connectToDevice(const QString &macAddress);
    void disconnectFromDevice();

signals:
    void deviceFound(const QString &name, const QString &mac);
    void connectionStateChanged(bool isConnected);
    void errorOccurred(const QString &errorMessage);
    void dataReceived(const AltimeterData &data);

private slots:
    void onDeviceDiscovered(const QBluetoothDeviceInfo &device);
    void onControllerStateChanged(QLowEnergyController::ControllerState state);
    void onControllerError(QLowEnergyController::Error error);
    void onServiceDiscovered(const QBluetoothUuid &serviceUuid);
    void onServiceStateChanged(QLowEnergyService::ServiceState state);
    void onServiceError(QLowEnergyService::ServiceError error);
    void onCharacteristicChanged(const QLowEnergyCharacteristic &characteristic, const QByteArray &value);

private:
    void parseAndNotify(const QByteArray &rawData);

    QBluetoothDeviceDiscoveryAgent *discoveryAgent;
    QLowEnergyController *centralController;
    QLowEnergyService *bleService;
    QLowEnergyCharacteristic notifyCharacteristic;
    QMap<QString, QBluetoothDeviceInfo> discoveredDevices;

    const QBluetoothUuid SERVICE_UUID = QBluetoothUuid(QStringLiteral("4fafc201-1fb5-459e-8fcc-c5c9c331914b"));
    const QBluetoothUuid CHARACTERISTIC_UUID = QBluetoothUuid(QStringLiteral("beb5483e-36e1-4688-b7f5-ea07361b26a8"));


    bool isScanning = false;
    bool isConnected = false;
};

#endif // BLE_ALTIMETER_CLIENT_H
