#include "ui/CommandEditDialog.h"
#include "ui_CommandEditDialog.h"

#include "core/CommandHistory.h"
#include "core/PacketBuilder.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QtGlobal>

CommandEditDialog::CommandEditDialog(QWidget *parent)
    : QDialog(parent), m_ui(new Ui::CommandEditDialog)
{
    m_ui->setupUi(this);

    m_id = m_ui->idEdit;
    m_protocol = m_ui->protocolCombo;
    m_group = m_ui->groupCombo;
    m_name = m_ui->nameEdit;
    m_sendFormat = m_ui->sendFormatCombo;
    m_sendData = m_ui->sendDataEdit;
    m_bcc = m_ui->bccCheck;
    m_replyFormat = m_ui->replyFormatCombo;
    m_reply = m_ui->replyEdit;
    m_fillReplyButton = m_ui->fillReplyButton;
    m_description = m_ui->descEdit;
    m_enabled = m_ui->enabledCheck;
    m_remark = m_ui->remarkEdit;

    m_protocol->addItem(QStringLiteral("新协议"), QStringLiteral("new"));
    m_protocol->addItem(QStringLiteral("旧协议"), QStringLiteral("old"));
    m_protocol->addItem(QStringLiteral("旧扩展协议"), QStringLiteral("old_ext"));

    m_group->addItem(QStringLiteral("数字"), QStringLiteral("digital"));
    m_group->addItem(QStringLiteral("频闪"), QStringLiteral("strobe"));
    m_group->addItem(QStringLiteral("公共"), QStringLiteral("common"));
    m_group->addItem(QStringLiteral("可编程"), QStringLiteral("program"));

    m_sendFormat->addItem(QStringLiteral("HEX"), QStringLiteral("hex"));
    m_sendFormat->addItem(QStringLiteral("ASCII（转义）"), QStringLiteral("ascii_escaped"));
    m_sendFormat->addItem(QStringLiteral("ASCII（旧设置）"), QStringLiteral("ascii"));

    m_replyFormat->addItem(QStringLiteral("HEX"), QStringLiteral("hex"));
    m_replyFormat->addItem(QStringLiteral("ASCII（转义）"), QStringLiteral("ascii_escaped"));
    m_replyFormat->addItem(QStringLiteral("ASCII（旧设置）"), QStringLiteral("ascii"));

    m_reply->setMaxLength(CommandItem::MaxFrameTextLength);

    m_ui->buttonBox->button(QDialogButtonBox::Ok)->setText(QStringLiteral("保存指令"));
    m_ui->buttonBox->button(QDialogButtonBox::Ok)->setProperty("role", QStringLiteral("primary"));
    m_ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));

    connect(m_ui->buttonBox, &QDialogButtonBox::accepted, this, &CommandEditDialog::validateAndAccept);
    connect(m_ui->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_fillReplyButton, &QPushButton::clicked, this, &CommandEditDialog::fillReplyFromLastRx);
}

CommandEditDialog::~CommandEditDialog()
{
    delete m_ui;
}

void CommandEditDialog::setLastRx(const QByteArray &rx)
{
    m_lastRx = rx;
}

void CommandEditDialog::setItem(const CommandItem &item)
{
    m_builtin = item.builtin;
    m_timeoutMode = item.timeoutMode.isEmpty() ? QStringLiteral("auto") : item.timeoutMode;
    m_timeoutMs = qBound(10, item.timeoutMs, 5000);
    m_id->setText(item.commandId);
    m_protocol->setCurrentIndex(qMax(0, m_protocol->findData(item.protocolType)));
    m_group->setCurrentIndex(qMax(0, m_group->findData(item.functionGroup)));
    m_name->setText(item.commandName);
    m_sendFormat->setCurrentIndex(qMax(0, m_sendFormat->findData(item.sendFormat)));
    m_sendData->setText(item.sendData);
    m_bcc->setChecked(item.enableBcc);
    m_replyFormat->setCurrentIndex(qMax(0, m_replyFormat->findData(item.expectedReplyFormat)));
    m_reply->setText(item.expectedReply);
    m_description->setText(item.description);
    m_enabled->setChecked(item.enabled);
    m_remark->setText(item.remark);
}

CommandItem CommandEditDialog::item() const
{
    CommandItem item;
    item.commandId = m_id->text().trimmed();
    item.protocolType = m_protocol->currentData().toString();
    item.functionGroup = m_group->currentData().toString();
    item.commandName = m_name->text().trimmed();
    item.sendFormat = m_sendFormat->currentData().toString();
    item.sendData = m_sendData->text();
    item.enableBcc = m_bcc->isChecked();
    item.expectedReplyFormat = m_replyFormat->currentData().toString();
    item.expectedReply = m_reply->text();
    item.matchRule = QStringLiteral("exact");
    item.timeoutMode = m_timeoutMode;
    item.timeoutMs = m_timeoutMs;
    item.description = m_description->text();
    item.enabled = m_enabled->isChecked();
    item.builtin = m_builtin;
    item.remark = m_remark->text();
    return item;
}

void CommandEditDialog::setIdEditable(bool editable)
{
    m_id->setReadOnly(!editable);
}

void CommandEditDialog::fillReplyFromLastRx()
{
    if (m_lastRx.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("无法填入"),
                             QStringLiteral("还没有收到过数据。请先单发或手动发送，待设备回复后再填入。"));
        return;
    }
    QString format = m_replyFormat->currentData().toString();
    const QString reply = CommandHistory::formatReplyText(m_lastRx, format);
    if (reply.size() > m_reply->maxLength()) {
        QMessageBox::warning(this, QStringLiteral("无法填入"), QStringLiteral("接收内容超过回复长度上限。"));
        return;
    }
    m_replyFormat->setCurrentIndex(m_replyFormat->findData(format));
    m_reply->setText(reply);
}

void CommandEditDialog::validateAndAccept()
{
    if (m_id->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("校验失败"), QStringLiteral("指令编号不能为空。"));
        return;
    }
    if (m_name->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("校验失败"), QStringLiteral("指令名称不能为空。"));
        return;
    }
    const CommandItem draft = item();
    bool ok = true;
    if (draft.sendFormat == QStringLiteral("ascii_escaped")) {
        PacketBuilder::decodeCommandText(draft.sendFormat, draft.sendData, &ok);
    }
    if (ok && draft.expectedReplyFormat == QStringLiteral("ascii_escaped")) {
        PacketBuilder::decodeCommandText(draft.expectedReplyFormat, draft.expectedReply, &ok);
    }
    if (!ok) {
        QMessageBox::warning(this, QStringLiteral("转义格式错误"),
                             QStringLiteral("发送内容或正确回复中的 \\x 后需跟两位十六进制，例如 \\x0D。"));
        return;
    }
    accept();
}
