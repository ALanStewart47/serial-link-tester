#include "ui/MultichannelDialog.h"
#include "ui_MultichannelDialog.h"

#include "core/PacketBuilder.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>

MultichannelDialog::MultichannelDialog(QWidget *parent)
    : QDialog(parent), m_ui(new Ui::MultichannelDialog)
{
    m_ui->setupUi(this);

    m_protocol = m_ui->planProtocol;
    m_protocolNote = m_ui->planProtocolNote;
    m_model = m_ui->planModel;
    m_channelCount = m_ui->planChannelCount;
    m_function = m_ui->planFunction;
    m_channels = m_ui->planChannels;
    m_value = m_ui->planValue;
    m_brightnessMax = m_ui->brightnessMaxCombo;
    m_unit = m_ui->unitCombo;
    m_readback = m_ui->planReadback;
    m_summary = m_ui->planSummary;
    m_preview = m_ui->planPreview;

    for (const QString &id : {QStringLiteral("new"), QStringLiteral("old"), QStringLiteral("old_ext")}) {
        m_protocol->addItem(TestPlan::protocolName(id), id);
    }
    m_ui->protocolRow->setColumnStretch(1, 1);

    for (const auto &id : TestPlan::functions()) {
        m_function->addItem(TestPlan::functionName(id), id);
    }

    m_brightnessMax->addItem(QStringLiteral("亮度上限255"), 255);
    m_brightnessMax->addItem(QStringLiteral("亮度上限999"), 999);

    m_unit->addItems({QStringLiteral("原始值（单位未确认）"), QStringLiteral("us"), QStringLiteral("0.1 us"),
                      QStringLiteral("ms"), QStringLiteral("0.1 ms")});

    m_ui->formGrid->setColumnStretch(1, 1);
    m_ui->formGrid->setColumnStretch(3, 2);

    m_preview->setColumnCount(3);
    m_preview->setHorizontalHeaderLabels(
        {QStringLiteral("步骤"), QStringLiteral("实际发送（按协议格式）"), QStringLiteral("完整期望回复")});
    m_preview->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_preview->setAlternatingRowColors(true);
    m_preview->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_preview->verticalHeader()->setVisible(false);

    m_ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    m_add = m_ui->buttonBox->addButton(QStringLiteral("加入测试计划"), QDialogButtonBox::AcceptRole);
    m_add->setObjectName(QStringLiteral("addGeneratedPlan"));
    m_add->setProperty("role", QStringLiteral("primary"));

    connect(m_ui->allChannelsButton, &QPushButton::clicked, this,
            [this] { m_channels->setText(QStringLiteral("1-%1").arg(m_channelCount->value())); });
    connect(m_ui->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_add, &QPushButton::clicked, this, [this] {
        preview();
        if (!m_steps.isEmpty()) {
            accept();
        }
    });

    auto updateRange = [this] {
        const auto p = parameters();
        m_value->setMaximum(TestPlan::maximum(p));
        m_brightnessMax->setEnabled(p.function == QStringLiteral("brightness"));
        m_unit->setEnabled(p.function != QStringLiteral("brightness")
                           && p.function != QStringLiteral("switch"));
        preview();
    };
    connect(m_protocol, &QComboBox::currentIndexChanged, this, [this, updateRange] {
        const QString protocol = m_protocol->currentData().toString();
        const QString previous = m_function->currentData().toString();
        {
            const QSignalBlocker blocker(m_function);
            m_function->clear();
            for (const auto &id : TestPlan::functions(protocol)) {
                m_function->addItem(TestPlan::functionName(id), id);
            }
            const int index = m_function->findData(previous);
            m_function->setCurrentIndex(index >= 0 ? index : 0);
        }
        m_channelCount->setMaximum(TestPlan::channelLimit(protocol));
        updateRange();
    });
    connect(m_function, &QComboBox::currentIndexChanged, this, updateRange);
    connect(m_brightnessMax, &QComboBox::currentIndexChanged, this, updateRange);
    connect(m_model, &QLineEdit::textChanged, this, &MultichannelDialog::preview);
    connect(m_channels, &QLineEdit::textChanged, this, &MultichannelDialog::preview);
    connect(m_channelCount, &QSpinBox::valueChanged, this, &MultichannelDialog::preview);
    connect(m_value, &QSpinBox::valueChanged, this, &MultichannelDialog::preview);
    connect(m_unit, &QComboBox::currentIndexChanged, this, &MultichannelDialog::preview);
    connect(m_readback, &QCheckBox::toggled, this, &MultichannelDialog::preview);

    updateRange();
}

MultichannelDialog::~MultichannelDialog()
{
    delete m_ui;
}

TestPlan::Parameters MultichannelDialog::parameters() const
{
    TestPlan::Parameters p;
    p.protocol = m_protocol->currentData().toString();
    p.model = m_model->text().trimmed();
    p.channelCount = m_channelCount->value();
    p.channels = m_channels->text();
    p.function = m_function->currentData().toString();
    p.value = m_value->value();
    p.brightnessMax = m_brightnessMax->currentData().toInt();
    p.pulseUnit = m_unit->currentText();
    p.readback = m_readback->isChecked();
    return p;
}

void MultichannelDialog::preview()
{
    const QString protocol = m_protocol->currentData().toString();
    m_protocolNote->setText(
        protocol == QStringLiteral("new")
            ? QStringLiteral("新协议：数字通道1～255，实际能力按型号填写；HEX发送自动追加BCC。")
        : protocol == QStringLiteral("old")
            ? QStringLiteral("旧协议：数字1～26映射A～Z，ASCII发送，不加BCC。普通旧协议不提供通道开关；T/"
                             "W亮度与ST/SW全局命令冲突，暂不可生成。")
            : QStringLiteral("旧扩展：数字1～26映射A～Z，逐通道$/"
                             "@发送，不加BCC。写入回复$不含通道与功能，请优先启用读回核对。"));
    QString error;
    m_steps.clear();
    const bool valid = TestPlan::generate(parameters(), &m_steps, &error);
    m_add->setEnabled(valid);
    m_preview->setRowCount(m_steps.size());
    if (!valid) {
        m_summary->setText(error);
        return;
    }
    m_summary->setText(QStringLiteral("已选择%1个通道；每轮%2条请求；%3。可在自动测试台选择遍历轮数。")
                           .arg(m_steps.size() / (m_readback->isChecked() ? 2 : 1))
                           .arg(m_steps.size())
                           .arg(m_readback->isChecked() ? QStringLiteral("设置确认＋参数读回核对")
                                                        : QStringLiteral("仅设置确认，不验证参数值")));
    for (int i = 0; i < m_steps.size(); ++i) {
        const auto &s = m_steps[i];
        QByteArray bytes =
            s.sendFormat == QStringLiteral("hex") ? PacketBuilder::fromHexText(s.sendData) : s.sendData.toLatin1();
        if (s.enableBcc) {
            bytes = PacketBuilder::appendBcc(bytes);
        }
        const QString wire = s.sendFormat == QStringLiteral("hex")
                                 ? PacketBuilder::toHexText(bytes) + QStringLiteral(" (HEX)")
                                 : s.sendData + QStringLiteral(" (ASCII)");
        const QStringList text = {s.commandName, wire, s.expectedReply};
        for (int c = 0; c < text.size(); ++c) {
            auto *cell = new QTableWidgetItem(text[c]);
            cell->setToolTip(text[c]);
            m_preview->setItem(i, c, cell);
        }
    }
}
