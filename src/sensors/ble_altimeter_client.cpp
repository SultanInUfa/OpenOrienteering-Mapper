#include "ble_altimeter_client.h"
#include <QByteArray>
#include <QStringList>

#ifdef Q_OS_ANDROID
#include <QtAndroid>
#endif

BleAltimeterClient::BleAltimeterClient(QObject *parent)
    : QObject(parent),
      discoveryAgent(new QBluetoothDeviceDiscoveryAgent(this)),
      centralController(nullptr),
      bleService(nullptr)
{
    connect(discoveryAgent, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered,
            this, &BleAltimeterClient::onDeviceDiscovered);
    connect(discoveryAgent, QOverload<QBluetoothDeviceDiscoveryAgent::Error>::of(&QBluetoothDeviceDiscoveryAgent::error),
            this, [this](QBluetoothDeviceDiscoveryAgent::Error error) {
                isScanning = false;
                emit errorOccurred(QString("Ошибка сканера Android/Qt: %1 (%2)").arg(error).arg(discoveryAgent->errorString()));
            });
    connect(discoveryAgent, &QBluetoothDeviceDiscoveryAgent::finished,
            this, [this]() {
                isScanning = false;
            });
}

BleAltimeterClient& BleAltimeterClient::instance()
{
    static BleAltimeterClient s_instance;
    return s_instance;
}

BleAltimeterClient::~BleAltimeterClient() {
    disconnectFromDevice();
    discoveryAgent->stop();
}

void BleAltimeterClient::startScanning() {
#ifdef Q_OS_ANDROID
    // Запрашиваем runtime-разрешения на Android (Location + Nearby Devices для Android 12+)
    const QStringList permissions = {
        QStringLiteral("android.permission.ACCESS_FINE_LOCATION"),
        QStringLiteral("android.permission.BLUETOOTH_SCAN"),
        QStringLiteral("android.permission.BLUETOOTH_CONNECT")
    };
    for (const QString &perm : permissions) {
        if (QtAndroid::checkPermission(perm) != QtAndroid::PermissionResult::Granted) {
            QtAndroid::requestPermissionsSync(QStringList{perm});
        }
    }
#endif

    if (isScanning) {
        discoveryAgent->stop();
    }
    discoveredDevices.clear();
    isScanning = true;
    discoveryAgent->start(QBluetoothDeviceDiscoveryAgent::LowEnergyMethod);
}

void BleAltimeterClient::stopScanning() {
    if (!isScanning) return;
    isScanning = false;
    discoveryAgent->stop();
}

void BleAltimeterClient::onDeviceDiscovered(const QBluetoothDeviceInfo &device) {
    // Показываем только BLE-устройства, но БЕЗ жёсткого фильтра по имени
    if (!(device.coreConfigurations() & QBluetoothDeviceInfo::LowEnergyCoreConfiguration)) {
        return;
    }

    QString deviceName = device.name();
    QString mac = device.address().toString();

    if (deviceName.isEmpty()) {
        deviceName = QStringLiteral("BLE Device");
    }

    discoveredDevices.insert(mac, device);
    emit deviceFound(deviceName, mac);
}

void BleAltimeterClient::connectToDevice(const QString &macAddress) {
    stopScanning();

    if (centralController) {
        centralController->disconnectFromDevice();
        centralController->deleteLater();
        centralController = nullptr;
    }

    QBluetoothDeviceInfo info;
    if (discoveredDevices.contains(macAddress)) {
        info = discoveredDevices.value(macAddress);
    } else {
        QBluetoothAddress address(macAddress);
        info = QBluetoothDeviceInfo(address, QString(), 0);
        info.setCoreConfigurations(QBluetoothDeviceInfo::LowEnergyCoreConfiguration);
    }

    centralController = QLowEnergyController::createCentral(info, this);
    centralController->setRemoteAddressType(QLowEnergyController::PublicAddress);

    connect(centralController, &QLowEnergyController::stateChanged,
            this, &BleAltimeterClient::onControllerStateChanged);
    connect(centralController, QOverload<QLowEnergyController::Error>::of(&QLowEnergyController::error),
            this, &BleAltimeterClient::onControllerError);
    connect(centralController, &QLowEnergyController::serviceDiscovered,
            this, &BleAltimeterClient::onServiceDiscovered);

    centralController->connectToDevice();
}

void BleAltimeterClient::onControllerStateChanged(QLowEnergyController::ControllerState state) {
    if (state == QLowEnergyController::ConnectedState) {
        isConnected = true;
        emit connectionStateChanged(true);
        centralController->discoverServices();
    } else if (state == QLowEnergyController::UnconnectedState) {
        if (isConnected) {
            isConnected = false;
            emit connectionStateChanged(false);
        }
        if (bleService) {
            bleService->deleteLater();
            bleService = nullptr;
        }
    }
}

void BleAltimeterClient::onControllerError(QLowEnergyController::Error error) {
    emit errorOccurred(QString("Ошибка GATT подключения: %1 (%2)").arg(error).arg(centralController ? centralController->errorString() : QString()));
}

void BleAltimeterClient::onServiceDiscovered(const QBluetoothUuid &serviceUuid) {
    if (serviceUuid == SERVICE_UUID) {
        bleService = centralController->createServiceObject(serviceUuid, this);
        if (!bleService) {
            emit errorOccurred("Ошибка: Сервис не найден при создании объекта!");
            return;
        }

        connect(bleService, &QLowEnergyService::stateChanged,
                this, &BleAltimeterClient::onServiceStateChanged);
        connect(bleService, &QLowEnergyService::characteristicChanged,
                this, &BleAltimeterClient::onCharacteristicChanged);
        connect(bleService, QOverload<QLowEnergyService::ServiceError>::of(&QLowEnergyService::error),
                this, &BleAltimeterClient::onServiceError);

        bleService->discoverDetails();
    }
}

void BleAltimeterClient::onServiceStateChanged(QLowEnergyService::ServiceState state) {
    if (state == QLowEnergyService::ServiceDiscovered) {
        notifyCharacteristic = bleService->characteristic(CHARACTERISTIC_UUID);
        if (notifyCharacteristic.isValid()) {
            QLowEnergyDescriptor cccd = notifyCharacteristic.descriptor(QBluetoothUuid::ClientCharacteristicConfiguration);
            if (cccd.isValid()) {
                // Строго 2 байта: 0x01, 0x00 (ENABLE_NOTIFICATION_VALUE)
                bleService->writeDescriptor(cccd, QByteArray::fromHex("0100"));
            } else {
                emit errorOccurred("Ошибка: Дескриптор 0x2902 (CCCD) не найден!");
            }
        } else {
            emit errorOccurred("Ошибка: Характеристика beb5483e... не найдена в сервисе!");
        }
    }
}

void BleAltimeterClient::onServiceError(QLowEnergyService::ServiceError error) {
    emit errorOccurred(QString("Ошибка сервиса GATT: %1").arg(error));
}

void BleAltimeterClient::onCharacteristicChanged(const QLowEnergyCharacteristic &characteristic, const QByteArray &value) {
    if (characteristic.uuid() == CHARACTERISTIC_UUID) {
        parseAndNotify(value);
    }
}

void BleAltimeterClient::parseAndNotify(const QByteArray &rawData) {
    QString cleanData = QString::fromUtf8(rawData).trimmed();
    QStringList parts = cleanData.split(";", QString::SkipEmptyParts);

    if (parts.size() >= 6) {
        AltimeterData parsedData;

        parsedData.altitude   = parts[0].trimmed();
        parsedData.signFlag   = parts[1].trimmed().toInt();
        parsedData.delta      = (parts.size() > 2) ? parts[2].trimmed() : "0.0";
        parsedData.timer      = (parts.size() > 3) ? parts[3].trimmed().toInt() : 0;
        parsedData.rtkQuality = (parts.size() > 4) ? parts[4].trimmed() : "No Fix";
        parsedData.satCount   = (parts.size() > 5) ? parts[5].trimmed() : "00";
        parsedData.altError   = (parts.size() > 6) ? parts[6].trimmed() : "0.0";

        if (parsedData.signFlag == 1 && !parsedData.altitude.startsWith("-")) {
            parsedData.altitude = "-" + parsedData.altitude;
        }

        emit dataReceived(parsedData);
    }
}

void BleAltimeterClient::disconnectFromDevice() {
    if (centralController) {
        centralController->disconnectFromDevice();
    }
    if (isConnected) {
        isConnected = false;
        emit connectionStateChanged(false);
    }
}
