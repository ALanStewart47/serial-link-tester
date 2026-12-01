#pragma once

#include "core/TestPlan.h"
#include <QDialog>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace Ui {
class MultichannelDialog;
}

class MultichannelDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MultichannelDialog(QWidget *parent = nullptr);
    ~MultichannelDialog() override;

    QList<CommandItem> steps() const { return m_steps; }

private:
    void preview();
    TestPlan::Parameters parameters() const;

    Ui::MultichannelDialog *m_ui = nullptr;
    QLineEdit *m_model = nullptr;
    QLineEdit *m_channels = nullptr;
    QSpinBox *m_channelCount = nullptr;
    QSpinBox *m_value = nullptr;
    QComboBox *m_protocol = nullptr;
    QComboBox *m_function = nullptr;
    QComboBox *m_brightnessMax = nullptr;
    QComboBox *m_unit = nullptr;
    QCheckBox *m_readback = nullptr;
    QTableWidget *m_preview = nullptr;
    QLabel *m_summary = nullptr;
    QLabel *m_protocolNote = nullptr;
    QPushButton *m_add = nullptr;
    QList<CommandItem> m_steps;
};
