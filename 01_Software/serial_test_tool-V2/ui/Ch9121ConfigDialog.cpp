#include "ui/Ch9121ConfigDialog.h"
#include "ui_Ch9121ConfigDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTimer>

using namespace Ch9121Config;

Ch9121ConfigDialog::Ch9121ConfigDialog(Ch9121ConfigClient *client, const DeviceSummary &device,
                                       QWidget *parent)
    : QDialog(parent), m_ui(new Ui::Ch9121ConfigDialog), m_client(client), m_mac(device.mac)
{
    m_ui->setupUi(this);
    setWindowModality(Qt::ApplicationModal);

    m_ui->macLabel->setText(QStringLiteral("设备MAC：%1").arg(formatMac(m_mac)));
    m_version = m_ui->versionLabel;
    m_form = m_ui->formHost;
    m_name = m_ui->deviceName;
    m_dhcp = m_ui->dhcp;
    m_ip = m_ui->deviceIp;
    m_mask = m_ui->netmask;
    m_gateway = m_ui->gateway;
    m_baud = m_ui->uartBaud;
    m_data = m_ui->uartData;
    m_stop = m_ui->uartStop;
    m_parity = m_ui->uartParity;
    m_status = m_ui->configStatus;
    m_read = m_ui->readConfig;
    m_write = m_ui->writeConfig;
    m_close = m_ui->closeButton;

    for (int baud :
         {300, 600, 1200, 2400, 4800, 9600, 14400, 19200, 38400, 57600, 115200, 230400, 460800, 921600}) {
        m_baud->addItem(QString::number(baud));
    }
    for (int bits : {5, 6, 7, 8}) {
        m_data->addItem(QString::number(bits), bits);
    }
    m_stop->addItem(QStringLiteral("1"), 1);
    m_stop->addItem(QStringLiteral("2"), 2);

    m_parity->addItem(QStringLiteral("无"), 4);
    m_parity->addItem(QStringLiteral("奇"), 0);
    m_parity->addItem(QStringLiteral("偶"), 1);
    m_parity->addItem(QStringLiteral("Mark（1）"), 2);
    m_parity->addItem(QStringLiteral("Space（0）"), 3);

    connect(m_read, &QPushButton::clicked, this, &Ch9121ConfigDialog::read);
    connect(m_write, &QPushButton::clicked, this, &Ch9121ConfigDialog::write);
    connect(m_close, &QPushButton::clicked, this, &Ch9121ConfigDialog::reject);
    connect(m_dhcp, &QCheckBox::toggled, this, &Ch9121ConfigDialog::updateControls);
    connect(client, &Ch9121ConfigClient::configRead, this, &Ch9121ConfigDialog::load);
    connect(client, &Ch9121ConfigClient::stateChanged, this, [this](Ch9121ConfigClient::State state) {
        using S = Ch9121ConfigClient::State;
        if (state == S::Reading) {
            m_status->setText(QStringLiteral("正在读取配置…"));
        } else if (state == S::FreshRead) {
            m_status->setText(QStringLiteral("正在重新读取并检查外部改动…"));
        } else if (state != S::Idle) {
            m_status->setText(QStringLiteral("正在写入并按MAC重新发现、读回验证（最长15秒）…"));
        }
        updateControls();
    });
    connect(client, &Ch9121ConfigClient::finished, this,
            [this](Ch9121ConfigClient::Result result, const QString &message) {
                using R = Ch9121ConfigClient::Result;
                if (result != R::Read && result != R::Verified && result != R::NoChange) {
                    m_baseline.reset();
                }
                m_status->setText(message);
                updateControls();
            });

    updateControls();
    QTimer::singleShot(0, this, &Ch9121ConfigDialog::read);
}

Ch9121ConfigDialog::~Ch9121ConfigDialog()
{
    delete m_ui;
}

void Ch9121ConfigDialog::updateControls()
{
    const bool busy = m_client->busy();
    m_form->setEnabled(!busy && m_baseline.has_value());
    for (auto *edit : {m_ip, m_mask, m_gateway}) {
        edit->setEnabled(!m_dhcp->isChecked());
    }
    m_read->setEnabled(!busy);
    m_write->setEnabled(!busy && m_baseline.has_value());
    m_close->setText(busy ? QStringLiteral("停止等待并关闭") : QStringLiteral("关闭"));
}

void Ch9121ConfigDialog::load(const DeviceConfig &config)
{
    if (config.mac != m_mac) {
        return;
    }
    m_baseline = config;
    m_name->setText(config.id);
    m_dhcp->setChecked(config.dhcpEnabled);
    m_ip->setText(config.ip.toString());
    m_mask->setText(config.netmask.toString());
    m_gateway->setText(config.gateway.toString());
    m_baud->setCurrentText(QString::number(config.uart1.baudRate));
    auto select = [](QComboBox *combo, int value) {
        int index = combo->findData(value);
        if (index < 0) {
            combo->addItem(QStringLiteral("未知值%1（保持）").arg(value), value);
            index = combo->count() - 1;
        }
        combo->setCurrentIndex(index);
    };
    select(m_data, config.uart1.dataBits);
    select(m_stop, config.uart1.stopBits);
    select(m_parity, static_cast<quint8>(config.uart1.parity));
    m_version->setText(QStringLiteral("硬件版本：0x%1　软件版本：0x%2")
                           .arg(config.hardwareVersion, 2, 16, QLatin1Char('0'))
                           .arg(config.softwareVersion, 2, 16, QLatin1Char('0')));
}

void Ch9121ConfigDialog::read()
{
    if (m_client->busy()) {
        return;
    }
    m_baseline.reset();
    updateControls();
    m_client->readConfig(m_mac);
}

void Ch9121ConfigDialog::write()
{
    if (m_client->busy() || !m_baseline) {
        return;
    }
    const auto &base = *m_baseline;
    ConfigEdits edits;
    if (m_name->text() != base.id) {
        edits.name = m_name->text();
    }
    if (m_dhcp->isChecked() != base.dhcpEnabled) {
        edits.dhcpEnabled = m_dhcp->isChecked();
    }
    if (!m_dhcp->isChecked()) {
        static const QRegularExpression dotted(QStringLiteral("^[0-9]{1,3}(\\.[0-9]{1,3}){3}$"));
        for (auto *edit : {m_ip, m_mask, m_gateway}) {
            if (!dotted.match(edit->text().trimmed()).hasMatch()) {
                m_status->setText(QStringLiteral("网络地址须为四段十进制IPv4格式，例如192.168.1.2。"));
                return;
            }
        }
        const QHostAddress ip(m_ip->text().trimmed());
        const QHostAddress mask(m_mask->text().trimmed());
        const QHostAddress gateway(m_gateway->text().trimmed());
        if (ip != base.ip) {
            edits.ip = ip;
        }
        if (mask != base.netmask) {
            edits.netmask = mask;
        }
        if (gateway != base.gateway) {
            edits.gateway = gateway;
        }
    }
    bool ok = false;
    const quint32 baud = m_baud->currentText().toUInt(&ok);
    if (!ok) {
        m_status->setText(QStringLiteral("请输入整数波特率。"));
        return;
    }
    if (baud != base.uart1.baudRate) {
        edits.baudRate = baud;
    }
    const auto data = static_cast<quint8>(m_data->currentData().toUInt());
    const auto stop = static_cast<quint8>(m_stop->currentData().toUInt());
    const auto parity = static_cast<UdpParity>(m_parity->currentData().toUInt());
    if (data != base.uart1.dataBits) {
        edits.dataBits = data;
    }
    if (stop != base.uart1.stopBits) {
        edits.stopBits = stop;
    }
    if (parity != base.uart1.parity) {
        edits.parity = parity;
    }
    QString error;
    if (!edits.empty() && !applyEdits(base, edits, &error)) {
        m_status->setText(error);
        return;
    }
    m_client->writeConfig(base, edits);
}

void Ch9121ConfigDialog::reject()
{
    m_client->cancel();
    QDialog::reject();
}
