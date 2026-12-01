#pragma once

#include "core/AutoSendEngine.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QList>
#include <QWidget>

class KpiTile;
class QLabel;
class QPushButton;
class QShowEvent;
class QStackedWidget;
class QTableWidget;
class QTimer;
class RateBar;
class StatusBadge;
class TrendChart;

class ResultPage : public QWidget
{
    Q_OBJECT

public:
    ResultPage(AutoSendEngine *engine, QWidget *parent = nullptr);
    void setLogStatus(const QString &status) { m_logStatus = status; }

protected:
    void showEvent(QShowEvent *event) override;

private slots:
    void onState(AutoSendEngine::State state, const QString &text);
    void onRoundFailed(quint64 roundIndex, bool timeout, const QByteArray &actual,
                       const QString &commandName);
    void refreshSummary();
    void sampleTrends();
    void clearAll();
    void exportDetails();
    bool saveReport(const QString &path, QString *error) const;
    void openLogDir();

private:
    void buildUi();
    void updateVerdictBanner();
    void updateDetailTabs();
    void switchDetailTab(int index);
    void refreshSlotTable();
    void flushFailures();

    struct FailureRecord
    {
        quint64 round;
        QDateTime time;
        QString command;
        bool timeout;
        QByteArray actual;
        quint64 receivedBytes;
    };
    static QStringList failureCells(const FailureRecord &record, qsizetype previewLimit);
    QList<FailureRecord> m_failures;
    int m_pendingFailures = 0;
    QString m_logStatus;

    AutoSendEngine *m_engine = nullptr;
    QTimer *m_refreshTimer = nullptr;
    QElapsedTimer m_verdictClock;

    StatusBadge *m_verdictBadge = nullptr;
    QLabel *m_verdictTitle = nullptr;
    QLabel *m_verdictDetail = nullptr;

    KpiTile *m_kpiSent = nullptr;
    KpiTile *m_kpiRecv = nullptr;
    KpiTile *m_kpiMatch = nullptr;
    KpiTile *m_kpiMismatch = nullptr;
    KpiTile *m_kpiTimeout = nullptr;
    KpiTile *m_kpiSettled = nullptr;

    QLabel *m_minResponse = nullptr;
    QLabel *m_avgResponse = nullptr;
    QLabel *m_maxResponse = nullptr;
    RateBar *m_lossBar = nullptr;
    RateBar *m_correctBar = nullptr;
    RateBar *m_successBar = nullptr;
    TrendChart *m_respTrend = nullptr;
    TrendChart *m_successTrend = nullptr;

    QPushButton *m_slotTabBtn = nullptr;
    QPushButton *m_channelTabBtn = nullptr;
    QPushButton *m_errorTabBtn = nullptr;
    QStackedWidget *m_detailStack = nullptr;
    QTableWidget *m_slotTable = nullptr;
    QTableWidget *m_channelTable = nullptr;
    QTableWidget *m_table = nullptr;

    QPushButton *m_clearButton = nullptr;
    QPushButton *m_exportButton = nullptr;
    QPushButton *m_openLogButton = nullptr;
};
