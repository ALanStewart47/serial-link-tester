#pragma once

#include "core/Ch9121ConfigClient.h"
#include <QDialog>
#include <optional>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QWidget;

namespace Ui {
class Ch9121ConfigDialog;
}

class Ch9121ConfigDialog : public QDialog
{
    Q_OBJECT

public:
    Ch9121ConfigDialog(Ch9121ConfigClient *client, const Ch9121Config::DeviceSummary &device,
                       QWidget *parent = nullptr);
    ~Ch9121ConfigDialog() override;

protected:
    void reject() override;

private:
    void load(const Ch9121Config::DeviceConfig &config);
    void read();
    void write();
    void updateControls();

    Ui::Ch9121ConfigDialog *m_ui = nullptr;
    Ch9121ConfigClient *m_client = nullptr;
    QByteArray m_mac;
    std::optional<Ch9121Config::DeviceConfig> m_baseline;
    QWidget *m_form = nullptr;
    QLineEdit *m_name = nullptr;
    QLineEdit *m_ip = nullptr;
    QLineEdit *m_mask = nullptr;
    QLineEdit *m_gateway = nullptr;
    QCheckBox *m_dhcp = nullptr;
    QComboBox *m_baud = nullptr;
    QComboBox *m_data = nullptr;
    QComboBox *m_stop = nullptr;
    QComboBox *m_parity = nullptr;
    QLabel *m_version = nullptr;
    QLabel *m_status = nullptr;
    QPushButton *m_read = nullptr;
    QPushButton *m_write = nullptr;
    QPushButton *m_close = nullptr;
};
