#include "app/MainWindow.h"

#include "core/IByteTransport.h"
#include "core/PacketBuilder.h"
#include "core/PlanAssessment.h"
#include "core/TestPlan.h"
#include "ui/AppStyle.h"
#include "ui/AutoSendPage.h"
#include "ui/BasicSerialPage.h"
#include "ui/CommandLibraryPage.h"
#include "ui/PortConnectionBar.h"
#include "ui/ResultPage.h"
#include "ui/SettingsPage.h"

#include <QCloseEvent>
#include <QCoreApplication>
#include <QDateTime>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace {
QString formatByteCount(quint64 bytes)
{
    if (bytes >= 1024ULL * 1024ULL) {
        return QStringLiteral("%1 MB").arg(static_cast<double>(bytes) / (1024.0 * 1024.0), 0, 'f', 2);
    }
    if (bytes >= 1024ULL) {
        return QStringLiteral("%1 KB").arg(static_cast<double>(bytes) / 1024.0, 0, 'f', 1);
    }
    return QStringLiteral("%1 B").arg(bytes);
}
} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    QString libErr;
    if (!m_library.load(&libErr)) {
        QMessageBox::warning(this, QStringLiteral("指令库载入失败"), libErr);
    }

    buildUi();

    connect(&m_link, &IByteTransport::logMessage, this, &MainWindow::onLogMessage);
    connect(&m_link, &IByteTransport::bytesSent, this,
            [this](const QByteArray &data) { recordBusActivity(QStringLiteral("TX"), data); });
    connect(&m_link, &IByteTransport::bytesReceived, this,
            [this](const QByteArray &data) { recordBusActivity(QStringLiteral("RX"), data); });
    connect(&m_link, &IByteTransport::sendFailed, this,
            [this](quint64 requestId, qint64 writtenBytes, const QString &reason) {
                if (requestId == 0) {
                    onLogMessage(
                        QStringLiteral("手动发送中断，已写入 %1 字节：%2").arg(writtenBytes).arg(reason));
                }
            });
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("串口测试工具"));
    const QRect area = QGuiApplication::primaryScreen()->availableGeometry();
    resize(qMin(1320, area.width() - 40), qMin(860, area.height() - 60));
    setMinimumSize(1040, 640);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *topWrap = new QWidget(central);
    auto *topLayout = new QVBoxLayout(topWrap);
    topLayout->setContentsMargins(10, 8, 10, 8);
    topLayout->setSpacing(0);
    m_portBar = new PortConnectionBar(&m_link, topWrap);
    topLayout->addWidget(m_portBar);
    root->addWidget(topWrap);

    auto *workspace = new QWidget(central);
    auto *workLayout = new QHBoxLayout(workspace);
    workLayout->setContentsMargins(0, 0, 0, 0);
    workLayout->setSpacing(0);

    // 左侧导航栏
    auto *sidebar = new QWidget(workspace);
    sidebar->setObjectName(QStringLiteral("sidebarRail"));
    sidebar->setAttribute(Qt::WA_StyledBackground, true);
    sidebar->setFixedWidth(182);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(10, 12, 10, 10);
    sideLayout->setSpacing(4);

    auto *brandRow = new QHBoxLayout;
    brandRow->setContentsMargins(12, 2, 8, 8);
    brandRow->setSpacing(8);
    auto *iconLabel = new QLabel(sidebar);
    iconLabel->setPixmap(QIcon(QStringLiteral(":/app-icon.ico")).pixmap(22, 22));
    auto *brandTextCol = new QVBoxLayout;
    brandTextCol->setContentsMargins(0, 0, 0, 0);
    brandTextCol->setSpacing(1);
    auto *brandTitle = new QLabel(QStringLiteral("SerialLink"), sidebar);
    brandTitle->setProperty("role", QStringLiteral("cardTitle"));
    auto *brandVer = new QLabel(QStringLiteral("V%1").arg(QCoreApplication::applicationVersion()), sidebar);
    brandVer->setProperty("role", QStringLiteral("muted"));
    brandTextCol->addWidget(brandTitle);
    brandTextCol->addWidget(brandVer);
    brandRow->addWidget(iconLabel);
    brandRow->addLayout(brandTextCol, 1);
    sideLayout->addLayout(brandRow);

    auto *sectionLabel = new QLabel(QStringLiteral("工作区"), sidebar);
    sectionLabel->setProperty("role", QStringLiteral("navSection"));
    sectionLabel->setContentsMargins(12, 4, 12, 4);
    sideLayout->addWidget(sectionLabel);

    m_pages = new QStackedWidget(workspace);
    m_serialPage = new BasicSerialPage(&m_link, m_pages);
    m_libraryPage = new CommandLibraryPage(&m_library, &m_link, m_pages);
    m_autoPage = new AutoSendPage(&m_library, &m_engine, &m_link, m_pages);
    m_resultPage = new ResultPage(&m_engine, m_pages);
    m_settingsPage = new SettingsPage(&m_log, m_pages);

    m_pages->addWidget(m_serialPage);
    m_pages->addWidget(m_libraryPage);
    m_pages->addWidget(m_autoPage);
    m_pages->addWidget(m_resultPage);
    m_pages->addWidget(m_settingsPage);

    addNavItem(sideLayout, QStringLiteral("收发监视"), QStringLiteral(":/icons/monitor.svg"), m_serialPage);
    addNavItem(sideLayout, QStringLiteral("指令库"), QStringLiteral(":/icons/library.svg"), m_libraryPage);
    addNavItem(sideLayout, QStringLiteral("自动测试台"), QStringLiteral(":/icons/play.svg"), m_autoPage);
    addNavItem(sideLayout, QStringLiteral("结果与报告"), QStringLiteral(":/icons/chart.svg"), m_resultPage);
    sideLayout->addStretch(1);

    auto *divider = new QFrame(sidebar);
    divider->setProperty("role", QStringLiteral("divider"));
    sideLayout->addWidget(divider);

    m_drawerToggle = new QPushButton(QStringLiteral("实时快照：展开"), sidebar);
    m_drawerToggle->setProperty("role", QStringLiteral("navItem"));
    m_drawerToggle->setProperty("active", false);
    m_drawerToggle->setIcon(AppStyle::tintedIcon(QStringLiteral(":/icons/drawer.svg"), QColor("#475569"), 16));
    m_drawerToggle->setIconSize(QSize(16, 16));
    m_drawerToggle->setCursor(Qt::PointingHandCursor);
    m_drawerToggle->setCheckable(true);
    m_drawerToggle->setChecked(true);
    sideLayout->addWidget(m_drawerToggle);

    addNavItem(sideLayout, QStringLiteral("设置与日志"), QStringLiteral(":/icons/settings.svg"), m_settingsPage);

    // 右侧主内容列：堆栈页面 + 底部实时总线快照条
    auto *contentCol = new QWidget(workspace);
    auto *contentLayout = new QVBoxLayout(contentCol);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    contentLayout->addWidget(m_pages, 1);

    m_liveDrawer = new QFrame(contentCol);
    m_liveDrawer->setObjectName(QStringLiteral("liveDrawer"));
    m_liveDrawer->setFixedHeight(34);
    auto *drawerLayout = new QHBoxLayout(m_liveDrawer);
    drawerLayout->setContentsMargins(14, 4, 14, 4);
    drawerLayout->setSpacing(10);
    auto *drawerTitle = new QLabel(QStringLiteral("总线快照"), m_liveDrawer);
    drawerTitle->setProperty("role", QStringLiteral("cardTitle"));
    m_drawerPreview = new QLabel(QStringLiteral("等待链路收发报文…"), m_liveDrawer);
    m_drawerPreview->setProperty("role", QStringLiteral("code"));
    m_drawerPreview->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *openMonitorBtn = new QPushButton(QStringLiteral("打开完整监视 →"), m_liveDrawer);
    openMonitorBtn->setProperty("role", QStringLiteral("ghost"));
    drawerLayout->addWidget(drawerTitle);
    drawerLayout->addWidget(m_drawerPreview, 1);
    drawerLayout->addWidget(openMonitorBtn);
    contentLayout->addWidget(m_liveDrawer);

    workLayout->addWidget(sidebar);
    workLayout->addWidget(contentCol, 1);
    root->addWidget(workspace, 1);
    setCentralWidget(central);

    selectPage(m_serialPage);

    connect(m_drawerToggle, &QPushButton::toggled, this, [this](bool on) {
        m_liveDrawer->setVisible(on);
        m_drawerToggle->setText(on ? QStringLiteral("实时快照：展开") : QStringLiteral("实时快照：收起"));
    });
    connect(openMonitorBtn, &QPushButton::clicked, this, [this] { selectPage(m_serialPage); });

    connect(m_libraryPage, &CommandLibraryPage::multichannelRequested, this, [this] {
        selectPage(m_autoPage);
        m_autoPage->generateMultichannelPlan();
    });
    connect(m_autoPage, &AutoSendPage::runningChanged, this, &MainWindow::onAutoRunningChanged);

    connect(&m_engine, &AutoSendEngine::started, this, &MainWindow::beginTestLog);
    connect(&m_engine, &AutoSendEngine::stateChanged, this, &MainWindow::onEngineStateForLog);
    connect(
        &m_engine, &AutoSendEngine::roundCompleted, this,
        [this](quint64 idx, AutoSendEngine::Outcome o, qint64 us, const QByteArray &a, const QString &name) {
            m_log.logRound(idx, o, us, a, name, m_engine.roundReceivedBytes());
        });
    connect(&m_engine, &AutoSendEngine::roundFailed, this,
            [this](quint64 idx, bool timeout, const QByteArray &a, const QString &name) {
                m_log.logException(idx, timeout, a, name, m_engine.roundReceivedBytes());
            });
    connect(&m_log, &LogManager::message, this, &MainWindow::onLogMessage);
    connect(&m_log, &LogManager::statusChanged, m_resultPage, &ResultPage::setLogStatus);
    connect(&m_log, &LogManager::idle, this, &MainWindow::onLogsIdle);

    // 精简底部遥测状态栏
    auto *footer = new QWidget(this);
    auto *footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(4, 0, 4, 0);
    footerLayout->setSpacing(12);

    m_statusMessageLabel = new QLabel(QStringLiteral("就绪"), footer);
    m_statusMessageLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *logStatus = new QLabel(footer);
    logStatus->setTextFormat(Qt::PlainText);
    logStatus->hide();
    m_telemetryLabel = new QLabel(QStringLiteral("TX: 0 B · RX: 0 B"), footer);
    m_telemetryLabel->setProperty("role", QStringLiteral("muted"));

    footerLayout->addWidget(m_statusMessageLabel, 1);
    footerLayout->addWidget(logStatus);
    footerLayout->addWidget(m_telemetryLabel);

    connect(&m_log, &LogManager::statusChanged, logStatus, [logStatus](const QString &status) {
        logStatus->setText(status);
        logStatus->setToolTip(status);
        logStatus->setVisible(!status.isEmpty());
    });

    statusBar()->setSizeGripEnabled(false);
    statusBar()->addPermanentWidget(footer, 1);

    m_statusMessageTimer = new QTimer(this);
    m_statusMessageTimer->setSingleShot(true);
    connect(m_statusMessageTimer, &QTimer::timeout, this,
            [this]() { m_statusMessageLabel->setText(QStringLiteral("就绪")); });

    m_telemetryTimer = new QTimer(this);
    m_telemetryTimer->setInterval(150);
    m_telemetryTimer->setSingleShot(true);
    connect(m_telemetryTimer, &QTimer::timeout, this, &MainWindow::flushTelemetry);

    m_logExitTimer = new QTimer(this);
    m_logExitTimer->setSingleShot(true);
    m_logExitTimer->setInterval(5000);
    connect(m_logExitTimer, &QTimer::timeout, this, [this] { askAboutLogClose(); });
}

void MainWindow::addNavItem(QVBoxLayout *navLayout, const QString &text, const QString &iconPath,
                            QWidget *page)
{
    auto *btn = new QPushButton(text, navLayout->parentWidget());
    btn->setProperty("role", QStringLiteral("navItem"));
    btn->setProperty("active", false);
    btn->setIcon(AppStyle::tintedIcon(iconPath, QColor("#475569"), 16));
    btn->setIconSize(QSize(16, 16));
    btn->setCursor(Qt::PointingHandCursor);
    navLayout->addWidget(btn);
    m_navButtons.insert(page, btn);
    m_navIcons.insert(page, iconPath);
    connect(btn, &QPushButton::clicked, this, [this, page] { selectPage(page); });
}

void MainWindow::selectPage(QWidget *page)
{
    if (!page || m_pages->indexOf(page) < 0) {
        return;
    }
    m_pages->setCurrentWidget(page);
    for (auto it = m_navButtons.begin(); it != m_navButtons.end(); ++it) {
        const bool active = (it.key() == page);
        if (it.value()->property("active").toBool() != active) {
            it.value()->setProperty("active", active);
            AppStyle::repolish(it.value());
        }
        const QString iconPath = m_navIcons.value(it.key());
        if (!iconPath.isEmpty()) {
            const QColor col = !it.value()->isEnabled() ? QColor("#cbd5e1")
                               : active                 ? QColor("#1d4ed8")
                                                        : QColor("#475569");
            it.value()->setIcon(AppStyle::tintedIcon(iconPath, col, 16));
        }
    }
}

void MainWindow::recordBusActivity(const QString &dir, const QByteArray &data)
{
    if (dir == QStringLiteral("TX")) {
        m_txBytes += static_cast<quint64>(data.size());
    } else {
        m_rxBytes += static_cast<quint64>(data.size());
    }
    const QByteArray sample = data.left(48);
    QString preview = PacketBuilder::toHexText(sample);
    if (data.size() > sample.size()) {
        preview += QStringLiteral(" … (%1 B)").arg(data.size());
    }
    m_latestBusText = QStringLiteral("[%1] %2  %3")
                          .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz")), dir,
                               preview);
    m_telemetryDirty = true;
    if (!m_telemetryTimer->isActive()) {
        m_telemetryTimer->start();
    }
}

void MainWindow::flushTelemetry()
{
    if (!m_telemetryDirty) {
        return;
    }
    m_telemetryDirty = false;
    m_telemetryLabel->setText(
        QStringLiteral("TX: %1 · RX: %2").arg(formatByteCount(m_txBytes), formatByteCount(m_rxBytes)));
    if (!m_latestBusText.isEmpty() && m_liveDrawer->isVisible()) {
        m_drawerPreview->setText(m_latestBusText);
        m_drawerPreview->setToolTip(m_latestBusText);
    }
}

void MainWindow::onLogMessage(const QString &message)
{
    m_statusMessageLabel->setText(message);
    m_statusMessageLabel->setToolTip(message);
    m_statusMessageTimer->start(5000);
}

void MainWindow::beginTestLog()
{
    const auto &cfg = m_engine.config();
    TestPlan::Document plan;
    plan.steps = cfg.playlist;
    plan.settings = {{"count", double(cfg.totalCount)},
                     {"cycles", false},
                     {"interval_ms", cfg.intervalMs},
                     {"detection", cfg.detectionEnabled},
                     {"by_duration", cfg.stopMode == AutoSendEngine::Config::StopMode::Duration},
                     {"duration_ms", qMax(1000, cfg.durationMs)},
                     {"timeout_manual", cfg.command.timeoutMode == "manual"},
                     {"timeout_ms", cfg.timeoutMsUsed},
                     {"min_success", cfg.passMinSuccessPercent},
                     {"max_loss", cfg.passMaxLossPercent},
                     {"link", cfg.portName},
                     {"serial_params", cfg.serialParams}};
    QByteArray snapshot = TestPlan::serialize(plan);
    if (snapshot.size() > TestPlan::MaxFileBytes) {
        plan.settings.remove(QStringLiteral("serial_params"));
        plan.settings.remove(QStringLiteral("link"));
        for (CommandItem &step : plan.steps) {
            step.timeoutMode = QStringLiteral("auto");
            step.timeoutMs = 10;
        }
        snapshot = TestPlan::serialize(plan);
    }
    m_log.beginSession(m_engine.playlistTitle(), m_engine.playlistSendSummary(), QString::fromUtf8(snapshot),
                       cfg.fullLog);
}

void MainWindow::onEngineStateForLog(AutoSendEngine::State state, const QString &text)
{
    if (state == AutoSendEngine::State::Finished || state == AutoSendEngine::State::Stopped) {
        const TestStatistics &s = m_engine.statistics();
        const QString summary =
            QStringLiteral("已发送 %1 接收 %2 匹配 %3 回复错误 %4 超时 %5；丢包率 %6 正确率 %7 总成功率 %8")
                .arg(s.sendCount())
                .arg(s.recvCount())
                .arg(s.matchCount())
                .arg(s.mismatchCount())
                .arg(s.timeoutCount())
                .arg(s.lossRateText(), s.correctRateText(), s.successRateText());
        const auto verdict = PlanAssessment::verdict(m_engine);
        m_log.endSession(summary
                         + QStringLiteral("；状态：%1；%2 %3；首字节响应：%4")
                               .arg(text, verdict.label, verdict.detail, s.respText())
                         + (m_engine.config().detectionEnabled ? QStringLiteral("；已结算%1；中断/未完成%2")
                                                                     .arg(s.completedCount())
                                                                     .arg(s.unresolvedCount())
                                                               : QString()));
    }
}

void MainWindow::onAutoRunningChanged(bool running)
{
    // 运行中锁指令库/设置，保留收发监视、自动测试台、结果与报告页。
    m_portBar->setTestRunning(running);
    m_serialPage->setTestRunning(running);
    for (auto it = m_navButtons.begin(); it != m_navButtons.end(); ++it) {
        QWidget *page = it.key();
        const bool keepEnabled = (page == m_autoPage || page == m_resultPage || page == m_serialPage);
        const bool enabled = !running || keepEnabled;
        it.value()->setEnabled(enabled);
        const QString iconPath = m_navIcons.value(page);
        if (!iconPath.isEmpty()) {
            const bool active = it.value()->property("active").toBool();
            const QColor col = !enabled ? QColor("#cbd5e1")
                               : active ? QColor("#1d4ed8")
                                        : QColor("#475569");
            it.value()->setIcon(AppStyle::tintedIcon(iconPath, col, 16));
        }
    }
    if (running) {
        QWidget *cur = m_pages->currentWidget();
        if (cur != m_autoPage && cur != m_resultPage && cur != m_serialPage) {
            selectPage(m_autoPage);
        }
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_waitingForLogExit) {
        event->ignore();
        return;
    }

    m_engine.abort(QStringLiteral("程序退出"));
    if (!m_log.isBusy()) {
        QMainWindow::closeEvent(event);
        return;
    }

    event->ignore();
    m_waitingForLogExit = true;
    m_autoPage->setEnabled(false);
    onLogMessage(QStringLiteral("正在保存日志，写入结束后关闭窗口。"));
    m_logExitTimer->start();
}

void MainWindow::onLogsIdle()
{
    if (!m_waitingForLogExit) {
        return;
    }
    m_logExitTimer->stop();
    const QString failure = m_log.lastCompletionError();
    if (failure.isEmpty()) {
        finishClose();
    } else {
        askAboutLogClose(failure);
    }
}

void MainWindow::askAboutLogClose(const QString &failure)
{
    dismissLogClosePrompt();
    auto *prompt = new QMessageBox(
        QMessageBox::Warning, QStringLiteral("退出串口测试工具"),
        failure.isEmpty() ? QStringLiteral("日志仍在写入。可以继续等待或取消退出。") : failure,
        QMessageBox::NoButton, this);
    m_logClosePrompt = prompt;
    prompt->setAttribute(Qt::WA_DeleteOnClose);
    prompt->setWindowModality(Qt::NonModal);
    auto *proceed = prompt->addButton(
        failure.isEmpty() ? QStringLiteral("继续等待") : QStringLiteral("退出程序"), QMessageBox::AcceptRole);
    auto *cancel = prompt->addButton(QStringLiteral("取消退出"), QMessageBox::RejectRole);
    prompt->setDefaultButton(cancel);
    connect(prompt, &QMessageBox::finished, this, [this, prompt, proceed, failure] {
        if (prompt != m_logClosePrompt) {
            return;
        }
        m_logClosePrompt = nullptr;
        if (prompt->clickedButton() == proceed) {
            if (failure.isEmpty()) {
                m_logExitTimer->start();
            } else {
                finishClose();
            }
        } else {
            m_waitingForLogExit = false;
            m_autoPage->setEnabled(true);
        }
    });
    prompt->show();
}

void MainWindow::dismissLogClosePrompt()
{
    auto *prompt = m_logClosePrompt;
    m_logClosePrompt = nullptr;
    if (prompt) {
        prompt->close();
    }
}

void MainWindow::finishClose()
{
    dismissLogClosePrompt();
    m_waitingForLogExit = false;
    QTimer::singleShot(0, this, &QWidget::close);
}
