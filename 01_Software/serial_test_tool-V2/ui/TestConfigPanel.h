#pragma once

#include <QWidget>

class QComboBox;
class QDoubleSpinBox;
class QRadioButton;
class QSpinBox;

namespace Ui {
class TestConfigPanel;
}

class TestConfigPanel : public QWidget
{
    Q_OBJECT

public:
    explicit TestConfigPanel(QWidget *parent = nullptr);
    ~TestConfigPanel() override;

    QRadioButton *detectRadio() const;
    QRadioButton *stressRadio() const;
    QSpinBox *intervalSpin() const;
    QRadioButton *stopCountRadio() const;
    QRadioButton *stopDurationRadio() const;
    QSpinBox *countSpin() const;
    QComboBox *countUnit() const;
    QSpinBox *durationSpin() const;
    QComboBox *durationUnit() const;
    QComboBox *timeoutModeCombo() const;
    QSpinBox *timeoutSpin() const;
    QDoubleSpinBox *passMinSuccess() const;
    QDoubleSpinBox *passMaxLoss() const;

private:
    Ui::TestConfigPanel *m_ui = nullptr;
};
