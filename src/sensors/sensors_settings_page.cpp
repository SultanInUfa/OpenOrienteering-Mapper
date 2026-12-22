#include "sensors_settings_page.h"

#include <QApplication>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLatin1String>
#include <QList>
#include <QListWidget>
#include <QPushButton>
#include <QSpacerItem>
#include <QStringList>
#include <QVariant>
#include <QWidget>

#ifdef QT_POSITIONING_LIB
#  include <QGeoPositionInfoSource>
#endif

#ifdef QT_SERIALPORT_LIB
#  include <QSerialPortInfo>
#endif

#include "settings.h"
#include "gui/util_gui.h"


namespace OpenOrienteering {

::BleAltimeterClient* SensorsSettingsPage::s_bleClient = nullptr;

::BleAltimeterClient* SensorsSettingsPage::bleClient()
{
	if (!s_bleClient)
	{
		s_bleClient = new ::BleAltimeterClient(nullptr);
		QObject::connect(qApp, &QApplication::aboutToQuit, []() {
			delete s_bleClient;
			s_bleClient = nullptr;
		});
	}
	return s_bleClient;
}


SensorsSettingsPage::SensorsSettingsPage(QWidget* parent)
: SettingsPage(parent)
{
	auto* form_layout = new QFormLayout(this);
	
#ifdef QT_POSITIONING_LIB
	form_layout->addRow(Util::Headline::create(tr("Location:")));
	
	position_source_box = new QComboBox();
	form_layout->addRow(tr("Source:"), position_source_box);
	
#ifdef QT_SERIALPORT_LIB
	auto const sources = QGeoPositionInfoSource::availableSources();
	if (sources.contains(QLatin1String("serialnmea"))
	    || sources.contains(QLatin1String("NMEA (OpenOrienteering)")))
	{
		nmea_serialport_box = new QComboBox();
		nmea_serialport_box->setEditable(true);
		form_layout->addRow(tr("Serial port (NMEA):"), nmea_serialport_box);
	}
#endif
	
	form_layout->addItem(Util::SpacerItem::create(this));
#endif

	// === Раздел BLE Ровер (Альтиметр) ===
	form_layout->addRow(Util::Headline::create(tr("BLE Ровер (Альтиметр):")));

	m_scanButton = new QPushButton(tr("Поиск"), this);
	m_scanButton->setMinimumHeight(36);
	connect(m_scanButton, &QPushButton::clicked, this, &SensorsSettingsPage::onStartScan);
	form_layout->addRow(m_scanButton);

	m_deviceListWidget = new QListWidget(this);
	m_deviceListWidget->setMinimumHeight(120);
	form_layout->addRow(tr("Устройства:"), m_deviceListWidget);

	connect(m_deviceListWidget, &QListWidget::itemSelectionChanged, this, [this]() {
		const bool hasSelection = m_deviceListWidget->currentItem() != nullptr;
		m_connectButton->setEnabled(hasSelection);
		if (hasSelection)
			m_selectedMac = m_deviceListWidget->currentItem()->data(Qt::UserRole).toString();
	});

	auto* button_container = new QWidget(this);
	auto* button_row = new QHBoxLayout(button_container);
	button_row->setContentsMargins(0, 0, 0, 0);

	m_connectButton = new QPushButton(tr("Подключить"), button_container);
	m_connectButton->setMinimumHeight(36);
	m_connectButton->setEnabled(false);
	connect(m_connectButton, &QPushButton::clicked, this, [this]() {
		if (!m_selectedMac.isEmpty())
			bleClient()->connectToDevice(m_selectedMac);
	});

	m_disconnectButton = new QPushButton(tr("Отключить"), button_container);
	m_disconnectButton->setMinimumHeight(36);
	m_disconnectButton->setEnabled(false);
	connect(m_disconnectButton, &QPushButton::clicked, this, [this]() {
		bleClient()->disconnectFromDevice();
	});

	button_row->addWidget(m_connectButton);
	button_row->addWidget(m_disconnectButton);
	form_layout->addRow(button_container);

	m_statusLabel = new QLabel(tr("Статус: Не подключено"), this);
	m_statusLabel->setStyleSheet(QStringLiteral("color: gray; padding: 4px;"));
	form_layout->addRow(m_statusLabel);

	// Связывание сигналов клиента
	auto* client = bleClient();
	connect(client, &::BleAltimeterClient::deviceFound, this, &SensorsSettingsPage::onDeviceFound);
	connect(client, &::BleAltimeterClient::connectionStateChanged, this, &SensorsSettingsPage::onConnectionStateChanged);
	connect(client, &::BleAltimeterClient::errorOccurred, this, &SensorsSettingsPage::onErrorOccurred);
	// =====================================
	
	updateWidgets();
}

SensorsSettingsPage::~SensorsSettingsPage()
{
	if (m_scanButton && m_scanButton->text() == tr("Остановить поиск"))
		bleClient()->stopScanning();
}


QString SensorsSettingsPage::title() const
{
	return tr("Sensors");
}


void SensorsSettingsPage::apply()
{
	auto& settings = Settings::getInstance();
	
	if (position_source_box)
		settings.setPositionSource(position_source_box->currentData().toString());
	if (nmea_serialport_box)
	{
		auto const port = nmea_serialport_box->currentText().trimmed();
		settings.setNmeaSerialPort(port == tr("Default") ? QString{} : port);
	}
	
	Settings::getInstance().applySettings();
}


void SensorsSettingsPage::reset()
{
	updateWidgets();
}


void SensorsSettingsPage::updateWidgets()
{
#ifdef QT_POSITIONING_LIB
	position_source_box->clear();
	
	auto const current_source_name = Settings::getInstance().positionSource();
	auto add_position_source = [this, &current_source_name](const QString& id) {
		auto display_name = id;
		if (display_name.isEmpty())
			//: Position source
			display_name = tr("Default");
		else if (display_name == QLatin1String("serialnmea"))
			//: Position source
			display_name = tr("NMEA (Qt)");
		else if (display_name == QLatin1String("NMEA (OpenOrienteering)"))
			//: Position source
			display_name = tr("NMEA (OpenOrienteering)");
		else if (display_name == QLatin1String("Windows"))
			//: Position source; product name, do not translate literally.
			display_name = tr("Windows");
		else if (display_name == QLatin1String("geoclue"))
			//: Position source; product name, do not translate literally.
			display_name = tr("GeoClue");
		else if (display_name == QLatin1String("corelocation"))
			//: Position source; product name, do not translate literally.
			display_name = tr("Core Location");
		position_source_box->addItem(display_name, id);
		if (id == current_source_name)
			position_source_box->setCurrentIndex(position_source_box->count()-1);
	};
	
	add_position_source(QString{});
	auto const position_sources = QGeoPositionInfoSource::availableSources();
	for (const auto& source : position_sources)
	{
		add_position_source(source);
	}
	
#ifdef QT_SERIALPORT_LIB
	if (nmea_serialport_box)
	{
		nmea_serialport_box->clear();
		nmea_serialport_box->addItem(tr("Default"));
		nmea_serialport_box->setCurrentIndex(0);
		
		auto const current_port_name = Settings::getInstance().nmeaSerialPort();
		auto add_serialport = [this, &current_port_name](const QString& display_name) {
			nmea_serialport_box->addItem(display_name);
			if (display_name == current_port_name)
				nmea_serialport_box->setCurrentIndex(nmea_serialport_box->count()-1);
		};
		
		auto const ports = QSerialPortInfo::availablePorts();
		for (auto const& port: ports)
		{
			add_serialport(port.portName());
		}
		if (nmea_serialport_box->currentIndex() == 0 && !current_port_name.isEmpty())
		{
			add_serialport(current_port_name);
		}
	}
#endif  // QT_SERIALPORT_LIB
#endif  // QT_POSITIONING_LIB
}


void SensorsSettingsPage::onStartScan()
{
	m_deviceListWidget->clear();
	m_selectedMac.clear();
	m_connectButton->setEnabled(false);

	bleClient()->startScanning();

	m_scanButton->setText(tr("Остановить поиск"));
	m_scanButton->disconnect();
	connect(m_scanButton, &QPushButton::clicked, this, &SensorsSettingsPage::onStopScan);
}


void SensorsSettingsPage::onStopScan()
{
	bleClient()->stopScanning();

	m_scanButton->setText(tr("Поиск"));
	m_scanButton->disconnect();
	connect(m_scanButton, &QPushButton::clicked, this, &SensorsSettingsPage::onStartScan);
}


void SensorsSettingsPage::onDeviceFound(const QString& name, const QString& mac)
{
	for (int i = 0; i < m_deviceListWidget->count(); ++i)
	{
		if (m_deviceListWidget->item(i)->data(Qt::UserRole).toString() == mac)
			return;
	}

	auto* item = new QListWidgetItem(QStringLiteral("%1\n%2").arg(name, mac), m_deviceListWidget);
	item->setData(Qt::UserRole, mac);
	m_deviceListWidget->addItem(item);
}


void SensorsSettingsPage::onConnectionStateChanged(bool isConnected)
{
	if (isConnected)
	{
		m_statusLabel->setText(tr("Статус: Подключено"));
		m_statusLabel->setStyleSheet(QStringLiteral("color: green; font-weight: bold; padding: 4px;"));
		m_connectButton->setEnabled(false);
		m_disconnectButton->setEnabled(true);
		m_scanButton->setEnabled(false);
	}
	else
	{
		m_statusLabel->setText(tr("Статус: Не подключено"));
		m_statusLabel->setStyleSheet(QStringLiteral("color: gray; padding: 4px;"));
		m_connectButton->setEnabled(m_deviceListWidget->currentItem() != nullptr);
		m_disconnectButton->setEnabled(false);
		m_scanButton->setEnabled(true);
	}
}


void SensorsSettingsPage::onErrorOccurred(const QString& errorMessage)
{
	m_statusLabel->setText(tr("Статус: %1").arg(errorMessage));
	m_statusLabel->setStyleSheet(QStringLiteral("color: red; padding: 4px;"));
}


}  // namespace OpenOrienteering
