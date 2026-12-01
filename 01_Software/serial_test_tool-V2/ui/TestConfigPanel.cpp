#include "ui/TestConfigPanel.h"
#include "ui_TestConfigPanel.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QRadioButton>
#include <QSpinBox>

TestConfigPanel::TestConfigPanel(QWidget *parent)
    : QWidget(parent), m_ui(new Ui::TestConfigPanel)
{
    m_ui->setupUi(this);

    auto *modeGroup = new QButtonGroup(this);
    modeGroup->addButton(m_ui->detectRadio);
    modeGroup->addButton(m_ui->stressRadio);

    auto *stopGroup = new QButtonGroup(this);
    stopGroup->addButton(m_ui->stopCountRadio);
    stopGroup->addButton(m_ui->stopDurationRadio);

    m_ui->countUnit->addItems({QStringLiteral("总发送条数"), QStringLiteral("遍历轮数")});

    m_ui->durationUnit->addItem(QStringLiteral("秒"), QStringLiteral("sec"));
    m_ui->durationUnit->addItem(QStringLiteral("分钟"), QStringLiteral("min"));
    m_ui->durationUnit->addItem(QStringLiteral("小时"), QStringLiteral("hour"));
    m_ui->durationUnit->setCurrentIndex(1);

    m_ui->timeoutModeCombo->addItem(QStringLiteral("自动（间隔×2）"), QStringLiteral("auto"));
    m_ui->timeoutModeCombo->addItem(QStringLiteral("手动超时"), QStringLiteral("manual"));

    m_ui->paramGrid->setColumnStretch(0, 1);
    m_ui->paramGrid->setColumnStretch(1, 1);
    m_ui->timeoutRow->setStretchFactor(m_ui->timeoutModeCombo, 1);
    m_ui->countRow->setStretchFactor(m_ui->countSpin, 1);
}

TestConfigPanel::~TestConfigPanel()
{
    delete m_ui;
}

QRadioButton *TestConfigPanel::detectRadio() const { return m_ui->detectRadio; }
QRadioButton *TestConfigPanel::stressRadio() const { return m_ui->stressRadio; }
QSpinBox *TestConfigPanel::intervalSpin() const { return m_ui->intervalSpin; }
QRadioButton *TestConfigPanel::stopCountRadio() const { return m_ui->stopCountRadio; }
QRadioButton *TestConfigPanel::stopDurationRadio() const { return m_ui->stopDurationRadio; }
QSpinBox *TestConfigPanel::countSpin() const { return m_ui->countSpin; }
QComboBox *TestConfigPanel::countUnit() const { return m_ui->countUnit; }
QSpinBox *TestConfigPanel::durationSpin() const { return m_ui->durationSpin; }
QComboBox *TestConfigPanel::durationUnit() const { return m_ui->durationUnit; }
QComboBox *TestConfigPanel::timeoutModeCombo() const { return m_ui->timeoutModeCombo; }
QSpinBox *TestConfigPanel::timeoutSpin() const { return m_ui->timeoutSpin; }
QDoubleSpinBox *TestConfigPanel::passMinSuccess() const { return m_ui->passMinSuccess; }
QDoubleSpinBox *TestConfigPanel::passMaxLoss() const { return m_ui->passMaxLoss; }
