#ifndef OPENORIENTEERING_SENSORS_SETTINGS_PAGE_H
#define OPENORIENTEERING_SENSORS_SETTINGS_PAGE_H

#include <QObject>
#include <QString>

#include "gui/widgets/settings_page.h"
#include "sensors/ble_altimeter_client.h"

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QWidget;

namespace OpenOrienteering {


class SensorsSettingsPage : public SettingsPage
{
Q_OBJECT
public:
	explicit SensorsSettingsPage(QWidget* parent = nullptr);
	
	~SensorsSettingsPage() override;
	
	QString title() const override;

	void apply() override;
	
	void reset() override;

	/// Возвращает единственный экземпляр BLE-клиента (живёт на уровне приложения)
	static ::BleAltimeterClient* bleClient();
	
protected:
	void updateWidgets();

private slots:
	void onStartScan();
	void onStopScan();
	void onDeviceFound(const QString& name, const QString& mac);
	void onConnectionStateChanged(bool isConnected);
	void onErrorOccurred(const QString& errorMessage);
	
private:
	QComboBox* position_source_box = nullptr;
	QComboBox* nmea_serialport_box = nullptr;

	// BLE Ровер
	static ::BleAltimeterClient* s_bleClient;
	QListWidget* m_deviceListWidget = nullptr;
	QPushButton* m_scanButton = nullptr;
	QPushButton* m_connectButton = nullptr;
	QPushButton* m_disconnectButton = nullptr;
	QLabel* m_statusLabel = nullptr;
	QString m_selectedMac;
};


}  // namespace OpenOrienteering

#endif  // OPENORIENTEERING_SENSORS_SETTINGS_PAGE_H
