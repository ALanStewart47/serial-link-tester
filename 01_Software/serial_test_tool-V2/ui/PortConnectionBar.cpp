#include "ui/PortConnectionBar.h"
#include "ui_PortConnectionBar.h"

#include "core/AppConfig.h"
#include "core/Ch9121ConfigProtocol.h"
#include "core/LinkHub.h"
#include "ui/AppStyle.h"
#include "ui/Ch9121ConfigDialog.h"
#include "ui/StatusBadge.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QSettings>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>

PortConnectionBar::PortConnectionBar(LinkHub *link, QWidget *parent)
    : QWidget(parent), m_ui(new Ui::PortConnectionBar), m_link(link)
{
    m_configClient = new Ch9121ConfigClient(this);
    buildUi();
    loadSettings();
    updateSerialParamsLabel();
    refreshPorts();
    refreshInterfaces();

    connect(m_configClient, &Ch9121ConfigClient::deviceDiscovered, this,
            [this](const Ch9121Config::DeviceSummary &device) {
                int index = -1;
                for (int i = 0; i < m_devices.size(); ++i) {
                    if (m_devices[i].mac == device.mac) {
                        index = i;
                        break;
                    }
                }
                if (index < 0) {
                    m_devices.append(device);
                } else {
                    m_devices[index] = device;
                }
                onDeviceDiscovered(device.id, device.ip.toString(), Ch9121Config::formatMac(device.mac));
            });
    connect(m_configClient, &Ch9121ConfigClient::configRead, this,
            [this](const Ch9121Config::DeviceConfig &config) {
                Ch9121Config::DeviceSummary summary{config.id, config.ip, config.mac, config.softwareVersion};
                for (auto &device : m_devices) {
                    if (device.mac == config.mac) {
                        device = summary;
                    }
                }
                onDeviceDiscovered(config.id, config.ip.toString(), Ch9121Config::formatMac(config.mac));
            });
    connect(m_configClient, &Ch9121ConfigClient::finished, this,
            [this](Ch9121ConfigClient::Result result, const QString &message) {
                if (m_scanning) {
                    onScanFinished();
                    if (result == Ch9121ConfigClient::Result::Error) {
                        QMessageBox::warning(this, QStringLiteral("扫描失败"), message);
                    }
                }
                updateControlState();
            });
    connect(m_configClient, &Ch9121ConfigClient::logMessage, m_link, &IByteTransport::logMessage);

    connect(m_link, &IByteTransport::portStateChanged, this, &PortConnectionBar::onPortStateChanged);

    connect(m_portCombo, &QComboBox::currentIndexChanged, this, &PortConnectionBar::saveSettings);
    connect(m_baudCombo, &QComboBox::currentTextChanged, this, &PortConnectionBar::saveSettings);
    connect(m_dataBitsCombo, &QComboBox::currentIndexChanged, this, [this] {
        updateSerialParamsLabel();
        saveSettings();
    });
    connect(m_parityCombo, &QComboBox::currentIndexChanged, this, [this] {
        updateSerialParamsLabel();
        saveSettings();
    });
    connect(m_stopBitsCombo, &QComboBox::currentIndexChanged, this, [this] {
        updateSerialParamsLabel();
        saveSettings();
    });
    connect(m_ifaceCombo, &QComboBox::currentIndexChanged, this, [this] {
        clearDevices();
        saveSettings();
        updateControlState();
    });
    connect(m_ipEdit, &QLineEdit::textChanged, this, &PortConnectionBar::saveSettings);
    connect(m_tcpPortSpin, &QSpinBox::valueChanged, this, &PortConnectionBar::saveSettings);

    updateControlState();
}

PortConnectionBar::~PortConnectionBar()
{
    delete m_ui;
}

void PortConnectionBar::setTestRunning(bool running)
{
    m_testRunning = running;
    updateControlState();
}

void PortConnectionBar::buildUi()
{
    m_ui->setupUi(this);
    setObjectName(QStringLiteral("connectionBar"));
    setAttribute(Qt::WA_StyledBackground, true);

    m_serialRadio = m_ui->serialRadio;
    m_networkRadio = m_ui->networkRadio;
    m_stack = m_ui->stack;

    m_portCombo = m_ui->portCombo;
    m_refreshButton = m_ui->refreshButton;
    m_refreshButton->setIcon(AppStyle::tintedIcon(QStringLiteral(":/icons/refresh.svg"), QColor("#475569"), 14));
    m_refreshButton->setIconSize(QSize(14, 14));
    m_baudCombo = m_ui->baudCombo;
    m_serialParamsButton = m_ui->serialParamsButton;
    m_openButton = m_ui->openButton;

    m_ifaceCombo = m_ui->ifaceCombo;
    m_scanButton = m_ui->scanButton;
    m_deviceCombo = m_ui->deviceCombo;
    m_ipEdit = m_ui->ipEdit;
    m_tcpPortSpin = m_ui->tcpPortSpin;
    m_configButton = m_ui->configButton;
    m_tcpButton = m_ui->tcpButton;
    m_configButton->setObjectName(QStringLiteral("configureDevice"));

    auto *modeGroup = new QButtonGroup(this);
    modeGroup->setExclusive(true);
    modeGroup->addButton(m_serialRadio, 0);
    modeGroup->addButton(m_networkRadio, 1);
    connect(modeGroup, &QButtonGroup::idClicked, this, &PortConnectionBar::onModeChanged);

    const QList<int> baudRates = {4800,  9600,   14400,  19200,  28800, 38400,
                                  57600, 115200, 230400, 460800, 921600};
    for (int baud : baudRates) {
        m_baudCombo->addItem(QString::number(baud), baud);
    }
    m_baudCombo->setCurrentIndex(m_baudCombo->findData(115200));

    m_deviceCombo->addItem(QStringLiteral("（扫描或手填 IP）"));
    m_tcpPortSpin->setValue(Ch9121Config::DefaultTcpPort);

    if (auto *serialLayout = qobject_cast<QHBoxLayout *>(m_ui->serialPage->layout())) {
        serialLayout->setStretchFactor(m_portCombo, 2);
    }
    if (auto *netLayout = qobject_cast<QHBoxLayout *>(m_ui->networkPage->layout())) {
        netLayout->setStretchFactor(m_ifaceCombo, 1);
        netLayout->setStretchFactor(m_deviceCombo, 1);
    }

    buildSerialParamsPopover();

    m_connBadge = new StatusBadge(QStringLiteral("未连接"), StatusBadge::Tone::Neutral, m_ui->badgeHost);
    m_ui->badgeHostLayout->addWidget(m_connBadge);

    connect(m_refreshButton, &QPushButton::clicked, this, &PortConnectionBar::refreshPorts);
    connect(m_openButton, &QPushButton::clicked, this, &PortConnectionBar::togglePort);
    connect(m_scanButton, &QPushButton::clicked, this, &PortConnectionBar::startScan);
    connect(m_tcpButton, &QPushButton::clicked, this, &PortConnectionBar::toggleTcp);
    connect(m_configButton, &QPushButton::clicked, this, &PortConnectionBar::configureDevice);
    connect(m_deviceCombo, &QComboBox::currentIndexChanged, this, &PortConnectionBar::onDeviceChosen);
}

void PortConnectionBar::buildSerialParamsPopover()
{
    m_serialParamsPopup = new QFrame(this, Qt::Popup);
    m_serialParamsPopup->setProperty("role", QStringLiteral("card"));
    auto *layout = new QVBoxLayout(m_serialParamsPopup);
    layout->setContentsMargins(12, 10, 12, 12);
    layout->setSpacing(8);

    auto *title = new QLabel(QStringLiteral("高级串口参数"), m_serialParamsPopup);
    title->setProperty("role", QStringLiteral("cardTitle"));
    layout->addWidget(title);

    auto *form = new QFormLayout;
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(8);

    m_dataBitsCombo = new QComboBox(m_serialParamsPopup);
    m_dataBitsCombo->addItem(QStringLiteral("8"), QSerialPort::Data8);
    m_dataBitsCombo->addItem(QStringLiteral("7"), QSerialPort::Data7);
    m_dataBitsCombo->addItem(QStringLiteral("6"), QSerialPort::Data6);
    m_dataBitsCombo->addItem(QStringLiteral("5"), QSerialPort::Data5);

    m_parityCombo = new QComboBox(m_serialParamsPopup);
    m_parityCombo->addItem(QStringLiteral("无"), QSerialPort::NoParity);
    m_parityCombo->addItem(QStringLiteral("偶"), QSerialPort::EvenParity);
    m_parityCombo->addItem(QStringLiteral("奇"), QSerialPort::OddParity);

    m_stopBitsCombo = new QComboBox(m_serialParamsPopup);
    m_stopBitsCombo->addItem(QStringLiteral("1"), QSerialPort::OneStop);
    m_stopBitsCombo->addItem(QStringLiteral("2"), QSerialPort::TwoStop);

    form->addRow(QStringLiteral("数据位"), m_dataBitsCombo);
    form->addRow(QStringLiteral("校验位"), m_parityCombo);
    form->addRow(QStringLiteral("停止位"), m_stopBitsCombo);
    layout->addLayout(form);

    connect(m_serialParamsButton, &QPushButton::clicked, this, [this] {
        if (m_serialParamsPopup->isVisible()) {
            m_serialParamsPopup->hide();
            return;
        }
        m_serialParamsPopup->adjustSize();
        const QPoint pos = m_serialParamsButton->mapToGlobal(QPoint(0, m_serialParamsButton->height() + 4));
        m_serialParamsPopup->move(pos);
        m_serialParamsPopup->show();
    });
}

void PortConnectionBar::updateSerialParamsLabel()
{
    QString parityShort = QStringLiteral("N");
    const auto parity = static_cast<QSerialPort::Parity>(m_parityCombo->currentData().toInt());
    if (parity == QSerialPort::EvenParity) {
        parityShort = QStringLiteral("E");
    } else if (parity == QSerialPort::OddParity) {
        parityShort = QStringLiteral("O");
    }
    m_serialParamsButton->setText(QStringLiteral("%1 · %2 · %3 ▾")
                                      .arg(m_dataBitsCombo->currentText(), parityShort,
                                           m_stopBitsCombo->currentText()));
}

void PortConnectionBar::updateConnectionBadge()
{
    if (m_link->isOpen()) {
        const QString full = QStringLiteral("%1 · %2").arg(m_link->portName(), m_link->paramsText());
        m_connBadge->setStatus(full, StatusBadge::Tone::Success);
        m_connBadge->setToolTip(QStringLiteral("链路已连接：%1").arg(full));
    } else if (m_link->isConnecting()) {
        m_connBadge->setStatus(QStringLiteral("连接中…"), StatusBadge::Tone::Warning);
        m_connBadge->setToolTip(QStringLiteral("正在建立网络透传连接…"));
    } else {
        m_connBadge->setStatus(QStringLiteral("未连接"), StatusBadge::Tone::Neutral);
        m_connBadge->setToolTip(QStringLiteral("尚未打开串口或网口连接"));
    }
}

bool PortConnectionBar::networkMode() const
{
    return m_networkRadio->isChecked();
}

void PortConnectionBar::onModeChanged()
{
    m_stack->setCurrentIndex(networkMode() ? 1 : 0);
    if (networkMode()) {
        refreshInterfaces();
    }
    saveSettings();
    updateControlState();
}

void PortConnectionBar::refreshPorts()
{
    const QString current = m_portCombo->currentData().toString();
    QSettings s(AppConfig::Org(), AppConfig::App());
    const QString remembered = s.value(AppConfig::Key::PortName).toString();

    m_portCombo->blockSignals(true);
    m_portCombo->clear();

    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &port : ports) {
        const QString label = port.description().isEmpty()
                                  ? port.portName()
                                  : QStringLiteral("%1 - %2").arg(port.portName(), port.description());
        m_portCombo->addItem(label, port.portName());
    }

    int index = m_portCombo->findData(current);
    if (index < 0) {
        index = m_portCombo->findData(remembered);
    }
    if (index >= 0) {
        m_portCombo->setCurrentIndex(index);
    }
    m_portCombo->blockSignals(false);
    updateControlState();
}

void PortConnectionBar::refreshInterfaces()
{
    const QString remembered = m_ifaceCombo->currentData().toString();
    QSettings s(AppConfig::Org(), AppConfig::App());
    const QString stored = s.value(AppConfig::Key::NetIface).toString();

    m_ifaceCombo->blockSignals(true);
    m_ifaceCombo->clear();
    const auto ifaces = Ch9121ConfigClient::availableInterfaces();
    for (const auto &iface : ifaces) {
        m_ifaceCombo->addItem(iface.displayName, iface.name);
    }
    int index = m_ifaceCombo->findData(remembered);
    if (index < 0) {
        index = m_ifaceCombo->findData(stored);
    }
    if (index < 0 && !stored.contains(QLatin1Char('|'))) {
        for (int i = 0; i < ifaces.size(); ++i) {
            if (ifaces[i].name.section(QLatin1Char('|'), 0, 0) == stored) {
                index = i;
                break;
            }
        }
    }
    if (index >= 0) {
        m_ifaceCombo->setCurrentIndex(index);
    }
    m_ifaceCombo->blockSignals(false);
    if (m_ifaceCombo->currentData().toString() != remembered) {
        clearDevices();
    }
}

void PortConnectionBar::clearDevices()
{
    m_devices.clear();
    m_deviceCombo->clear();
    m_deviceCombo->addItem(QStringLiteral("（扫描或手填 IP）"));
}

bool PortConnectionBar::selectConfigInterface()
{
    const QString key = m_ifaceCombo->currentData().toString();
    for (const auto &iface : Ch9121ConfigClient::availableInterfaces()) {
        if (iface.name == key) {
            return m_configClient->setInterface(iface);
        }
    }
    QMessageBox::warning(this, QStringLiteral("网卡不可用"),
                         QStringLiteral("所选网卡已不可用，请重新切换到网口模式刷新网卡。"));
    return false;
}

void PortConnectionBar::startScan()
{
    if (m_testRunning || m_configuring || m_configClient->busy() || m_link->isConnecting()) {
        return;
    }
    if (!selectConfigInterface()) {
        return;
    }
    clearDevices();
    m_scanning = true;
    updateControlState();
    m_configClient->startScan();
}

void PortConnectionBar::configureDevice()
{
    if (m_testRunning || m_scanning || m_configuring || m_link->isOpen() || m_link->isConnecting()) {
        return;
    }
    const auto mac = m_deviceCombo->currentData(Qt::UserRole + 1).toByteArray();
    for (const auto &device : m_devices) {
        if (device.mac != mac) {
            continue;
        }
        if (!selectConfigInterface()) {
            return;
        }
        const auto selected = device;
        m_configuring = true;
        updateControlState();
        Ch9121ConfigDialog dialog(m_configClient, selected, this);
        dialog.exec();
        m_configuring = false;
        updateControlState();
        return;
    }
}

void PortConnectionBar::onDeviceDiscovered(const QString &id, const QString &ip, const QString &mac)
{
    const QString label = QStringLiteral("%1  %2  %3").arg(id, ip, mac);
    if (m_deviceCombo->count() == 1 && m_deviceCombo->itemData(0).toString().isEmpty()) {
        m_deviceCombo->blockSignals(true);
        m_deviceCombo->clear();
        m_deviceCombo->blockSignals(false);
    }
    const QByteArray macBytes = Ch9121Config::parseMac(mac);
    int index = m_deviceCombo->findData(macBytes, Qt::UserRole + 1);
    if (index < 0) {
        const bool blocked = m_deviceCombo->blockSignals(true);
        m_deviceCombo->addItem(label, ip);
        index = m_deviceCombo->count() - 1;
        m_deviceCombo->setItemData(index, macBytes, Qt::UserRole + 1);
        m_deviceCombo->blockSignals(blocked);
    } else {
        m_deviceCombo->setItemText(index, label);
        m_deviceCombo->setItemData(index, ip);
    }
    if (index == m_deviceCombo->currentIndex()) {
        m_ipEdit->setText(ip);
    }
    updateControlState();
}

void PortConnectionBar::onScanFinished()
{
    m_scanning = false;
    if (m_deviceCombo->count() == 0
        || (m_deviceCombo->count() == 1 && m_deviceCombo->itemData(0).toString().isEmpty())) {
        m_deviceCombo->blockSignals(true);
        m_deviceCombo->clear();
        m_deviceCombo->addItem(QStringLiteral("（未发现，可手填 IP）"));
        m_deviceCombo->blockSignals(false);
    }
    updateControlState();
}

void PortConnectionBar::onDeviceChosen(int index)
{
    const QString ip = m_deviceCombo->itemData(index).toString();
    if (!ip.isEmpty()) {
        m_ipEdit->setText(ip);
    }
    updateControlState();
}

void PortConnectionBar::togglePort()
{
    if (m_link->serial().isOpen()) {
        m_link->serial().close();
        return;
    }

    const QString portName = m_portCombo->currentData().toString();
    if (portName.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("串口未选择"), QStringLiteral("请先选择串口。"));
        return;
    }

    bool baudOk = false;
    const qint32 baud = m_baudCombo->currentText().toInt(&baudOk);
    if (!baudOk || baud <= 0) {
        QMessageBox::warning(this, QStringLiteral("波特率非法"), QStringLiteral("请输入有效的波特率。"));
        return;
    }

    const auto dataBits = static_cast<QSerialPort::DataBits>(m_dataBitsCombo->currentData().toInt());
    const auto parity = static_cast<QSerialPort::Parity>(m_parityCombo->currentData().toInt());
    const auto stopBits = static_cast<QSerialPort::StopBits>(m_stopBitsCombo->currentData().toInt());

    m_link->network().close();

    QString error;
    if (!m_link->serial().open(portName, baud, dataBits, parity, stopBits, &error)) {
        QMessageBox::critical(this, QStringLiteral("打开串口失败"), error);
        return;
    }
    saveSettings();
}

void PortConnectionBar::toggleTcp()
{
    if (m_link->network().isOpen() || m_link->network().isConnecting()) {
        m_link->network().close();
        updateControlState();
        return;
    }

    const QHostAddress ip(m_ipEdit->text().trimmed());
    if (ip.protocol() != QAbstractSocket::IPv4Protocol || !Ch9121Config::isUsableIpv4(ip)) {
        QMessageBox::warning(this, QStringLiteral("IP 无效"),
                             QStringLiteral("请先扫描设备，或填写有效的 IPv4 地址。"));
        return;
    }

    m_link->serial().close();
    m_link->network().connectToHost(ip, static_cast<quint16>(m_tcpPortSpin->value()));
    saveSettings();
    updateControlState();
}

void PortConnectionBar::onPortStateChanged(bool)
{
    m_openButton->setText(m_link->serial().isOpen() ? QStringLiteral("关闭串口")
                                                    : QStringLiteral("打开串口"));
    updateControlState();
}

void PortConnectionBar::loadSettings()
{
    QSettings s(AppConfig::Org(), AppConfig::App());
    const QString baud = s.value(AppConfig::Key::Baud, QStringLiteral("115200")).toString();
    m_baudCombo->setCurrentText(baud);
    m_dataBitsCombo->setCurrentIndex(s.value(AppConfig::Key::DataBits, 0).toInt());
    m_parityCombo->setCurrentIndex(s.value(AppConfig::Key::Parity, 0).toInt());
    m_stopBitsCombo->setCurrentIndex(s.value(AppConfig::Key::StopBits, 0).toInt());
    m_ipEdit->setText(s.value(AppConfig::Key::NetIp).toString());
    m_tcpPortSpin->setValue(s.value(AppConfig::Key::NetTcpPort, Ch9121Config::DefaultTcpPort).toInt());
    const int mode = s.value(AppConfig::Key::LinkMode, 0).toInt();
    if (mode == 1) {
        m_networkRadio->setChecked(true);
        m_stack->setCurrentIndex(1);
    }
}

void PortConnectionBar::saveSettings()
{
    QSettings s(AppConfig::Org(), AppConfig::App());
    s.setValue(AppConfig::Key::Baud, m_baudCombo->currentText());
    s.setValue(AppConfig::Key::DataBits, m_dataBitsCombo->currentIndex());
    s.setValue(AppConfig::Key::Parity, m_parityCombo->currentIndex());
    s.setValue(AppConfig::Key::StopBits, m_stopBitsCombo->currentIndex());
    s.setValue(AppConfig::Key::PortName, m_portCombo->currentData().toString());
    s.setValue(AppConfig::Key::LinkMode, networkMode() ? 1 : 0);
    s.setValue(AppConfig::Key::NetIp, m_ipEdit->text().trimmed());
    s.setValue(AppConfig::Key::NetTcpPort, m_tcpPortSpin->value());
    s.setValue(AppConfig::Key::NetIface, m_ifaceCombo->currentData().toString());
}

void PortConnectionBar::updateControlState()
{
    const bool serialOpen = m_link->serial().isOpen();
    const bool netOpen = m_link->network().isOpen();
    const bool connecting = m_link->network().isConnecting();
    const bool busy = serialOpen || netOpen || connecting;
    const bool canEdit = !busy && !m_testRunning && !m_scanning && !m_configuring;

    m_serialRadio->setEnabled(canEdit);
    m_networkRadio->setEnabled(canEdit);

    m_portCombo->setEnabled(canEdit);
    m_refreshButton->setEnabled(canEdit);
    m_baudCombo->setEnabled(canEdit);
    m_serialParamsButton->setEnabled(canEdit);
    if (!canEdit && m_serialParamsPopup->isVisible()) {
        m_serialParamsPopup->hide();
    }
    m_dataBitsCombo->setEnabled(canEdit);
    m_parityCombo->setEnabled(canEdit);
    m_stopBitsCombo->setEnabled(canEdit);
    m_openButton->setEnabled(!m_testRunning && !connecting && !netOpen && !m_scanning && !m_configuring);
    m_openButton->setProperty("role", serialOpen ? QStringLiteral("danger") : QStringLiteral("primary"));
    AppStyle::repolish(m_openButton);

    m_ifaceCombo->setEnabled(canEdit);
    m_scanButton->setEnabled(!m_testRunning && !m_scanning && !connecting && !m_configuring);
    m_deviceCombo->setEnabled(canEdit);
    m_ipEdit->setEnabled(canEdit);
    m_tcpPortSpin->setEnabled(canEdit);
    m_tcpButton->setEnabled(!m_testRunning && !m_scanning && !m_configuring);
    m_tcpButton->setProperty("role", (netOpen || connecting) ? QStringLiteral("danger")
                                                             : QStringLiteral("primary"));
    AppStyle::repolish(m_tcpButton);
    m_configButton->setEnabled(
        networkMode() && canEdit
        && Ch9121Config::isValidMac(m_deviceCombo->currentData(Qt::UserRole + 1).toByteArray()));

    if (connecting) {
        m_tcpButton->setText(QStringLiteral("取消连接"));
    } else if (netOpen) {
        m_tcpButton->setText(QStringLiteral("断开"));
    } else {
        m_tcpButton->setText(QStringLiteral("连接设备"));
    }

    updateConnectionBadge();
}
