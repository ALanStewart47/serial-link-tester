#pragma once

#include "core/AutoSendEngine.h"
#include "core/CommandLibrary.h"
#include "core/LinkHub.h"
#include "core/LogManager.h"

#include <QHash>
#include <QMainWindow>

class AutoSendPage;
class BasicSerialPage;
class CommandLibraryPage;
class PortConnectionBar;
class QCloseEvent;
class QFrame;
class QLabel;
class QMessageBox;
class QPushButton;
class QStackedWidget;
class QTimer;
class QVBoxLayout;
class ResultPage;
class SettingsPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onLogMessage(const QString &message);
    void onAutoRunningChanged(bool running);
    void onEngineStateForLog(AutoSendEngine::State state, const QString &text);

private:
    void buildUi();
    void selectPage(QWidget *page);
    void addNavItem(QVBoxLayout *navLayout, const QString &text, const QString &iconPath, QWidget *page);
    void recordBusActivity(const QString &dir, const QByteArray &data);
    void flushTelemetry();
    void beginTestLog();
    void onLogsIdle();
    void askAboutLogClose(const QString &failure = {});
    void dismissLogClosePrompt();
    void finishClose();

    LinkHub m_link;
    CommandLibrary m_library;
    AutoSendEngine m_engine{&m_link};
    LogManager m_log;

    PortConnectionBar *m_portBar = nullptr;
    QStackedWidget *m_pages = nullptr;
    QHash<QWidget *, QPushButton *> m_navButtons;
    QHash<QWidget *, QString> m_navIcons;

    BasicSerialPage *m_serialPage = nullptr;
    CommandLibraryPage *m_libraryPage = nullptr;
    AutoSendPage *m_autoPage = nullptr;
    ResultPage *m_resultPage = nullptr;
    SettingsPage *m_settingsPage = nullptr;

    QFrame *m_liveDrawer = nullptr;
    QLabel *m_drawerPreview = nullptr;
    QPushButton *m_drawerToggle = nullptr;

    QLabel *m_statusMessageLabel = nullptr;
    QLabel *m_telemetryLabel = nullptr;
    QTimer *m_statusMessageTimer = nullptr;
    QTimer *m_telemetryTimer = nullptr;
    QTimer *m_logExitTimer = nullptr;
    QMessageBox *m_logClosePrompt = nullptr;
    bool m_waitingForLogExit = false;

    quint64 m_txBytes = 0;
    quint64 m_rxBytes = 0;
    QString m_latestBusText;
    bool m_telemetryDirty = false;
};
