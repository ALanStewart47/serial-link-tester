#include "ui/CommandLibraryPage.h"

#include "core/CommandHistory.h"
#include "core/CommandItem.h"
#include "core/CommandLibrary.h"
#include "core/IByteTransport.h"
#include "core/PacketBuilder.h"
#include "ui/CommandEditDialog.h"
#include "ui/CommandTreeBuilder.h"
#include "ui/SectionCard.h"
#include "ui/StatusBadge.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {
constexpr int kIdRole = Qt::UserRole + 1;
} // namespace

CommandLibraryPage::CommandLibraryPage(CommandLibrary *library, IByteTransport *transport, QWidget *parent)
    : QWidget(parent), m_library(library), m_transport(transport)
{
    buildUi();
    connect(m_library, &CommandLibrary::changed, this, &CommandLibraryPage::reload);
    connect(m_transport, &IByteTransport::sendStarted, this, &CommandLibraryPage::onSelectionChanged);
    connect(m_transport, &IByteTransport::portStateChanged, this, &CommandLibraryPage::onSelectionChanged);
    connect(m_transport, &IByteTransport::sendCompleted, this, [this](quint64 id) {
        if (id == 0 && !m_pendingCommandId.isEmpty()) {
            CommandHistory::recordRecent(m_pendingCommandId);
            m_pendingCommandId.clear();
        }
        onSelectionChanged();
    });
    const auto sendInterrupted = [this](quint64 id) {
        if (id == 0) {
            m_pendingCommandId.clear();
        }
        onSelectionChanged();
    };
    connect(m_transport, &IByteTransport::sendFailed, this, sendInterrupted);
    connect(m_transport, &IByteTransport::sendCancelled, this, sendInterrupted);
    reload();
    onSelectionChanged();
}

void CommandLibraryPage::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(10);

    auto *split = new QSplitter(Qt::Horizontal, this);
    split->setChildrenCollapsible(false);
    split->setHandleWidth(6);

    // 左侧：指令树表
    auto *listCard = new SectionCard(QStringLiteral("协议指令库"), QString(), split);

    auto *multiBtn = new QPushButton(QStringLiteral("多通道计划…"), listCard);
    multiBtn->setObjectName(QStringLiteral("libraryMultichannel"));
    multiBtn->setProperty("role", QStringLiteral("softPrimary"));
    multiBtn->setToolTip(QStringLiteral("选择功能、通道范围和参数，生成独立测试计划，不扩充原始指令库存"));

    auto *dataBtn = new QPushButton(QStringLiteral("数据管理"), listCard);
    dataBtn->setProperty("hasMenu", true);
    auto *dataMenu = new QMenu(dataBtn);
    QAction *importAct = dataMenu->addAction(QStringLiteral("导入指令库（JSON / CSV）…"));
    QAction *exportAct = dataMenu->addAction(QStringLiteral("导出全部指令…"));
    dataMenu->addSeparator();
    QAction *restoreAct = dataMenu->addAction(QStringLiteral("恢复出厂默认库…"));
    dataBtn->setMenu(dataMenu);
    listCard->addHeaderWidget(multiBtn);
    listCard->addHeaderWidget(dataBtn);

    m_searchEdit = new QLineEdit(listCard);
    m_searchEdit->setPlaceholderText(QStringLiteral("搜索名称 / 编号 / 发送内容 / 备注"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMinimumWidth(220);

    m_addButton = new QPushButton(QStringLiteral("+ 新增指令"), listCard);
    m_addButton->setProperty("role", QStringLiteral("primary"));

    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(8);
    toolbar->addWidget(m_searchEdit, 1);
    toolbar->addWidget(m_addButton);
    listCard->bodyLayout()->addLayout(toolbar);

    m_tree = new QTreeWidget(listCard);
    m_tree->setColumnCount(5);
    m_tree->setHeaderLabels({QStringLiteral("名称 / 分组"), QStringLiteral("发送内容"),
                             QStringLiteral("正确回复"), QStringLiteral("说明"), QStringLiteral("状态")});
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_tree->setColumnWidth(0, 240);
    m_tree->setColumnWidth(1, 165);
    m_tree->setColumnWidth(2, 130);
    m_tree->setColumnWidth(3, 180);
    m_tree->setUniformRowHeights(true);
    m_tree->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tree->setAlternatingRowColors(true);
    listCard->bodyLayout()->addWidget(m_tree, 1);

    // 右侧：常驻指令详情与快速调试检查器
    auto *inspectorCard = new SectionCard(QStringLiteral("指令详情与调试"), QString(), split);
    inspectorCard->setMinimumWidth(310);
    m_inspectorBadge = new StatusBadge(QStringLiteral("未选中"), StatusBadge::Tone::Neutral, inspectorCard);
    inspectorCard->addHeaderWidget(m_inspectorBadge);

    auto *idBox = new QFrame(inspectorCard);
    idBox->setProperty("role", QStringLiteral("subtleCard"));
    auto *idLayout = new QVBoxLayout(idBox);
    idLayout->setContentsMargins(10, 8, 10, 8);
    idLayout->setSpacing(3);
    m_inspectorName = new QLabel(QStringLiteral("请从左侧列表选择一条指令"), idBox);
    m_inspectorName->setProperty("role", QStringLiteral("cardTitle"));
    m_inspectorName->setWordWrap(true);
    m_inspectorId = new QLabel(QStringLiteral("—"), idBox);
    m_inspectorId->setProperty("role", QStringLiteral("code"));
    m_inspectorId->setTextInteractionFlags(Qt::TextSelectableByMouse);
    idLayout->addWidget(m_inspectorName);
    idLayout->addWidget(m_inspectorId);
    inspectorCard->bodyLayout()->addWidget(idBox);

    auto addFieldBox = [inspectorCard](const QString &caption, QLabel **outLabel) {
        auto *box = new QFrame(inspectorCard);
        box->setProperty("role", QStringLiteral("subtleCard"));
        auto *layout = new QVBoxLayout(box);
        layout->setContentsMargins(10, 8, 10, 8);
        layout->setSpacing(4);
        auto *title = new QLabel(caption, box);
        title->setProperty("role", QStringLiteral("muted"));
        auto *val = new QLabel(QStringLiteral("—"), box);
        val->setProperty("role", QStringLiteral("code"));
        val->setWordWrap(true);
        val->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(title);
        layout->addWidget(val);
        inspectorCard->bodyLayout()->addWidget(box);
        *outLabel = val;
    };

    addFieldBox(QStringLiteral("发送文本"), &m_inspectorSend);
    addFieldBox(QStringLiteral("实际线缆发送帧（含 BCC 预览）"), &m_inspectorWire);
    addFieldBox(QStringLiteral("期望回复"), &m_inspectorReply);

    m_inspectorDesc = new QLabel(inspectorCard);
    m_inspectorDesc->setProperty("role", QStringLiteral("muted"));
    m_inspectorDesc->setWordWrap(true);
    inspectorCard->bodyLayout()->addWidget(m_inspectorDesc);
    inspectorCard->bodyLayout()->addStretch(1);

    m_sendButton = new QPushButton(QStringLiteral("立即单发"), inspectorCard);
    m_sendButton->setProperty("role", QStringLiteral("primary"));
    m_sendButton->setToolTip(QStringLiteral("把选中指令立即发送一次（需先用顶部连接条打开串口或网口）"));

    m_fillExpectedButton = new QPushButton(QStringLiteral("填入最近接收"), inspectorCard);
    m_fillExpectedButton->setToolTip(
        QStringLiteral("把最近一包接收写入选中指令的正确回复（内置指令请先复制）"));
    m_copyButton = new QPushButton(QStringLiteral("复制"), inspectorCard);
    m_editButton = new QPushButton(QStringLiteral("修改"), inspectorCard);
    m_deleteButton = new QPushButton(QStringLiteral("删除"), inspectorCard);
    m_deleteButton->setProperty("role", QStringLiteral("danger"));

    auto *primaryActions = new QHBoxLayout;
    primaryActions->setSpacing(8);
    primaryActions->addWidget(m_sendButton, 1);
    primaryActions->addWidget(m_fillExpectedButton);

    auto *manageActions = new QHBoxLayout;
    manageActions->setSpacing(8);
    manageActions->addWidget(m_copyButton, 1);
    manageActions->addWidget(m_editButton, 1);
    manageActions->addWidget(m_deleteButton);

    inspectorCard->bodyLayout()->addLayout(primaryActions);
    inspectorCard->bodyLayout()->addLayout(manageActions);

    split->addWidget(listCard);
    split->addWidget(inspectorCard);
    split->setStretchFactor(0, 7);
    split->setStretchFactor(1, 3);
    split->setSizes({760, 340});
    root->addWidget(split, 1);

    connect(multiBtn, &QPushButton::clicked, this, &CommandLibraryPage::multichannelRequested);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &CommandLibraryPage::onSearchChanged);
    connect(m_tree, &QTreeWidget::itemSelectionChanged, this, &CommandLibraryPage::onSelectionChanged);
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, &CommandLibraryPage::editCommand);
    connect(m_addButton, &QPushButton::clicked, this, &CommandLibraryPage::addCommand);
    connect(m_copyButton, &QPushButton::clicked, this, &CommandLibraryPage::copyCommand);
    connect(m_editButton, &QPushButton::clicked, this, &CommandLibraryPage::editCommand);
    connect(m_deleteButton, &QPushButton::clicked, this, &CommandLibraryPage::deleteCommand);
    connect(m_sendButton, &QPushButton::clicked, this, &CommandLibraryPage::sendOnce);
    connect(m_fillExpectedButton, &QPushButton::clicked, this, &CommandLibraryPage::fillExpectedFromLastRx);
    connect(importAct, &QAction::triggered, this, &CommandLibraryPage::importLibrary);
    connect(exportAct, &QAction::triggered, this, &CommandLibraryPage::exportLibrary);
    connect(restoreAct, &QAction::triggered, this, &CommandLibraryPage::restoreDefaults);
}

void CommandLibraryPage::reload()
{
    m_tree->clear();

    const QString needle = m_searchEdit->text().trimmed();
    CommandTreeBuilder::appendGroupedCommands(m_tree, m_library->items(), needle, false, kIdRole,
                                              [this](QTreeWidgetItem *leaf, const CommandItem &item) {
                                                  leaf->setText(0, item.commandName);
                                                  leaf->setText(1, item.sendData);
                                                  leaf->setText(2, item.expectedReply);
                                                  leaf->setText(3, item.description);
                                                  QString status;
                                                  if (item.builtin) {
                                                      status += QStringLiteral("内置");
                                                  }
                                                  if (!item.enabled) {
                                                      status += status.isEmpty() ? QStringLiteral("禁用")
                                                                                 : QStringLiteral("·禁用");
                                                  }
                                                  leaf->setText(4, status);
                                                  for (int c = 0; c < 5; ++c) {
                                                      leaf->setToolTip(c, leaf->text(c));
                                                  }
                                                  if (!item.enabled) {
                                                      for (int c = 0; c < m_tree->columnCount(); ++c) {
                                                          leaf->setForeground(c, Qt::gray);
                                                      }
                                                  }
                                              });

    if (m_tree->topLevelItemCount() > 0) {
        m_tree->topLevelItem(0)->setSizeHint(0, QSize(0, 30));
    }
    m_tree->expandAll();
    onSelectionChanged();
}

QString CommandLibraryPage::selectedCommandId() const
{
    const QList<QTreeWidgetItem *> sel = m_tree->selectedItems();
    if (sel.isEmpty()) {
        return {};
    }
    return sel.first()->data(0, kIdRole).toString();
}

void CommandLibraryPage::updateInspector(const CommandItem *item)
{
    if (!item) {
        m_inspectorBadge->setStatus(QStringLiteral("未选中"), StatusBadge::Tone::Neutral);
        m_inspectorName->setText(QStringLiteral("请从左侧列表选择一条指令"));
        m_inspectorId->setText(QStringLiteral("—"));
        m_inspectorSend->setText(QStringLiteral("—"));
        m_inspectorWire->setText(QStringLiteral("—"));
        m_inspectorReply->setText(QStringLiteral("—"));
        m_inspectorDesc->setText(QString());
        return;
    }

    if (!item->enabled) {
        m_inspectorBadge->setStatus(QStringLiteral("已禁用"), StatusBadge::Tone::Warning);
    } else if (item->builtin) {
        m_inspectorBadge->setStatus(QStringLiteral("内置只读"), StatusBadge::Tone::Primary);
    } else {
        m_inspectorBadge->setStatus(QStringLiteral("自定义"), StatusBadge::Tone::Success);
    }

    m_inspectorName->setText(item->commandName);
    m_inspectorId->setText(item->commandId);
    m_inspectorSend->setText(QStringLiteral("%1（%2）").arg(item->sendData, item->sendFormat.toUpper()));

    bool ok = true;
    QByteArray payload = item->sendFormat == QStringLiteral("ascii")
        ? PacketBuilder::fromAsciiEscaped(item->sendData, &ok)
        : PacketBuilder::decodeCommandText(item->sendFormat, item->sendData, &ok);
    if (ok && item->sendFormat == QStringLiteral("hex") && item->enableBcc) {
        payload = PacketBuilder::appendBcc(payload);
    }
    m_inspectorWire->setText(ok ? QStringLiteral("%1%2").arg(PacketBuilder::toHexText(payload),
                                                            item->enableBcc ? QStringLiteral("  [含 BCC]")
                                                                            : QString())
                                : QStringLiteral("（报文格式解析失败）"));

    m_inspectorReply->setText(item->expectedReply.isEmpty()
                                  ? QStringLiteral("（空：收到任意回复即算成功）")
                                  : QStringLiteral("%1（%2）")
                                        .arg(item->expectedReply, item->expectedReplyFormat.toUpper()));

    QStringList meta;
    if (!item->description.isEmpty()) {
        meta << item->description;
    }
    if (!item->remark.isEmpty()) {
        meta << QStringLiteral("备注：%1").arg(item->remark);
    }
    m_inspectorDesc->setText(meta.join(QLatin1Char('\n')));
}

void CommandLibraryPage::onSelectionChanged()
{
    const QString id = selectedCommandId();
    const CommandItem *item = id.isEmpty() ? nullptr : m_library->findById(id);
    const bool isLeaf = item != nullptr;
    const bool builtin = isLeaf && item->builtin;

    m_copyButton->setEnabled(isLeaf);
    m_editButton->setEnabled(isLeaf && !builtin);
    m_deleteButton->setEnabled(isLeaf && !builtin);
    m_sendButton->setEnabled(isLeaf && !m_transport->isSendPending());
    m_fillExpectedButton->setEnabled(isLeaf);
    updateInspector(item);
}

void CommandLibraryPage::onSearchChanged()
{
    reload();
}

void CommandLibraryPage::addCommand()
{
    CommandEditDialog dlg(this);
    CommandItem fresh;
    fresh.commandId = m_library->makeUniqueId(QStringLiteral("USER_CMD"));
    fresh.protocolType = QStringLiteral("new");
    fresh.functionGroup = QStringLiteral("common");
    fresh.builtin = false;
    dlg.setItem(fresh);
    dlg.setLastRx(m_transport->lastRx());
    dlg.setIdEditable(true);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    CommandItem item = dlg.item();
    item.builtin = false;
    QString err;
    if (!m_library->addItem(item, &err)) {
        QMessageBox::warning(this, QStringLiteral("新增失败"), err);
    }
}

void CommandLibraryPage::copyCommand()
{
    const QString id = selectedCommandId();
    const CommandItem *src = id.isEmpty() ? nullptr : m_library->findById(id);
    if (!src) {
        return;
    }
    CommandEditDialog dlg(this);
    CommandItem copy = *src;
    copy.builtin = false;
    copy.commandId = m_library->makeUniqueId(src->commandId);
    copy.commandName = src->commandName + QStringLiteral("（副本）");
    dlg.setItem(copy);
    dlg.setLastRx(m_transport->lastRx());
    dlg.setIdEditable(true);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    CommandItem item = dlg.item();
    item.builtin = false;
    QString err;
    if (!m_library->addItem(item, &err)) {
        QMessageBox::warning(this, QStringLiteral("复制失败"), err);
    }
}

void CommandLibraryPage::editCommand()
{
    const QString id = selectedCommandId();
    const CommandItem *src = id.isEmpty() ? nullptr : m_library->findById(id);
    if (!src || src->builtin) {
        return; // 内置指令不可编辑
    }
    CommandEditDialog dlg(this);
    dlg.setItem(*src);
    dlg.setLastRx(m_transport->lastRx());
    dlg.setIdEditable(false); // 主键不可改
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    QString err;
    if (!m_library->updateItem(dlg.item(), &err)) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), err);
    }
}

void CommandLibraryPage::deleteCommand()
{
    const QString id = selectedCommandId();
    const CommandItem *src = id.isEmpty() ? nullptr : m_library->findById(id);
    if (!src || src->builtin) {
        return;
    }
    const auto ret =
        QMessageBox::question(this, QStringLiteral("删除确认"),
                              QStringLiteral("确定删除指令「%1」吗？此操作不可撤销。").arg(src->commandName));
    if (ret != QMessageBox::Yes) {
        return;
    }
    QString err;
    if (!m_library->removeItem(id, &err)) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), err);
    }
}

void CommandLibraryPage::restoreDefaults()
{
    const auto ret = QMessageBox::question(
        this, QStringLiteral("恢复默认确认"),
        QStringLiteral("恢复默认会用内置指令库覆盖当前全部指令（含你新增/修改的指令），确定继续吗？"));
    if (ret != QMessageBox::Yes) {
        return;
    }
    QString err;
    if (!m_library->restoreDefaults(&err)) {
        QMessageBox::warning(this, QStringLiteral("恢复失败"), err);
    }
}

void CommandLibraryPage::importLibrary()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入指令库"), QString(),
        QStringLiteral("指令库 (*.json *.csv);;JSON (*.json);;CSV (*.csv);;所有文件 (*.*)"));
    if (path.isEmpty()) {
        return;
    }
    QString err;
    const int n = m_library->importFromFile(path, &err);
    if (n < 0) {
        QMessageBox::warning(this, QStringLiteral("导入失败"), err);
    } else {
        QMessageBox::information(this, QStringLiteral("导入完成"),
                                 QStringLiteral("已导入 %1 条指令（ID 冲突的已自动改名）。").arg(n));
    }
}

void CommandLibraryPage::exportLibrary()
{
    QString selected = QStringLiteral("JSON (*.json)");
    QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出指令库"),
                                                QStringLiteral("commands_export.json"),
                                                QStringLiteral("JSON (*.json);;CSV (*.csv)"), &selected);
    if (path.isEmpty()) {
        return;
    }
    if (QFileInfo(path).suffix().isEmpty()) {
        path += selected.contains(QStringLiteral("csv"), Qt::CaseInsensitive) ? QStringLiteral(".csv")
                                                                              : QStringLiteral(".json");
    }
    QString err;
    if (!m_library->exportToFile(path, &err)) {
        QMessageBox::warning(this, QStringLiteral("导出失败"), err);
    } else {
        QMessageBox::information(
            this, QStringLiteral("导出完成"),
            QStringLiteral("已导出 %1 条指令到：\n%2").arg(m_library->items().size()).arg(path));
    }
}

void CommandLibraryPage::sendOnce()
{
    if (m_transport->isSendPending()) {
        return;
    }
    const QString id = selectedCommandId();
    const CommandItem *cmd = id.isEmpty() ? nullptr : m_library->findById(id);
    if (!cmd) {
        return;
    }
    if (!m_transport->isOpen()) {
        QMessageBox::warning(this, QStringLiteral("未连接"),
                             QStringLiteral("请先用窗口顶部的连接条打开串口或网口，再单发指令。"));
        return;
    }
    bool ok = true;
    // 保留旧 ASCII 指令的单发行为，显式转义格式与自动测试共用解析规则。
    QByteArray payload = cmd->sendFormat == QStringLiteral("ascii")
        ? PacketBuilder::fromAsciiEscaped(cmd->sendData, &ok)
        : PacketBuilder::decodeCommandText(cmd->sendFormat, cmd->sendData, &ok);
    if (ok && cmd->sendFormat == QStringLiteral("hex") && cmd->enableBcc) {
        payload = PacketBuilder::appendBcc(payload);
    }
    if (!ok) {
        QMessageBox::warning(this, QStringLiteral("发送内容格式错误"),
                             QStringLiteral("指令「%1」的发送内容无法解析。").arg(cmd->commandName));
        return;
    }
    QString err;
    m_pendingCommandId = cmd->commandId;
    if (!m_transport->requestSend(0, payload, 0, &err)) {
        m_pendingCommandId.clear();
        QMessageBox::critical(this, QStringLiteral("发送失败"), err);
    }
    onSelectionChanged();
}

void CommandLibraryPage::fillExpectedFromLastRx()
{
    QString err;
    if (!CommandHistory::fillExpectedReply(m_library, selectedCommandId(), m_transport->lastRx(), &err)) {
        QMessageBox::warning(this, QStringLiteral("无法填入"), err);
    }
}
