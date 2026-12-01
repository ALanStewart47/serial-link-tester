#pragma once

#include "core/AutoSendEngine.h"
#include "core/CommandItem.h"
#include "core/PlaylistStore.h"

#include <QElapsedTimer>
#include <QList>
#include <QStringList>
#include <QWidget>

class CommandLibrary;
class IByteTransport;
class KpiTile;
class StatusBadge;
class TestConfigPanel;

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QRadioButton;
class QShowEvent;
class QSpinBox;
class QStackedWidget;
class QTableWidget;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;

class AutoSendPage : public QWidget
{
    Q_OBJECT

public:
    AutoSendPage(CommandLibrary *library, AutoSendEngine *engine, IByteTransport *transport,
                 QWidget *parent = nullptr);
    void generateMultichannelPlan();

signals:
    void runningChanged(bool running);

protected:
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void reloadCommands();
    void onCommandChanged();
    void onLibrarySelectionChanged();
    void onPlaylistSelectionChanged();
    void onLibraryDoubleClicked(QTreeWidgetItem *item, int column);
    void onTimeoutModeChanged();
    void onModeChanged();
    void onStopModeChanged();
    void startTest();
    void stopTest();
    void onEngineState(AutoSendEngine::State state, const QString &text);
    void refreshStats();
    void toggleFavorite();
    void fillExpectedFromLastRx();
    void addCurrentToPlaylist();
    void removeSelectedFromPlaylist();
    void movePlaylistItem(int delta);
    void clearPlaylist();

private:
    void buildUi();
    QWidget *buildPlaylistPanel(QWidget *parent);
    QWidget *buildRightWorkbench(QWidget *parent);
    QWidget *buildControlBar(QWidget *parent);
    void switchLiveTab(int index);
    void connectSignals();

    void setControlsLocked(bool locked);
    void updateModeControlsEnabled();
    void updateStopModeControlsEnabled();
    void loadSettings();
    void saveSettings();
    void updateFavoriteButton();
    void updateVerdict();
    int durationMsFromUi() const;
    void applyDurationMsToUi(int durationMs);
    bool detectionEnabled() const;
    QString currentCommandId() const;
    QStringList selectedLibraryIds() const;
    void syncPlaylistView(int selectRow = -1);
    void syncPlaylistFromDragDrop();
    void refreshSlotTable();
    void highlightCurrentSlot();
    void appendToPlaylist(const QStringList &ids);
    void selectTreeCommand(const QString &commandId);
    CommandItem currentCommand() const;
    void savePlan();
    void openPlan();
    void updatePlanSummary();
    QJsonObject planSettings() const;
    bool applyPlanSettings(const QJsonObject &settings, QString *error);

    CommandLibrary *m_library = nullptr;
    AutoSendEngine *m_engine = nullptr;
    IByteTransport *m_transport = nullptr;
    QTimer *m_refreshTimer = nullptr;
    PlaylistStore m_store;
    bool m_previewFromPlaylist = false;
    bool m_loading = true;
    int m_highlightedSlot = -1;
    QStringList m_cachedFavorites;
    QStringList m_cachedRecents;

    QPushButton *m_generatePlan = nullptr;
    QPushButton *m_planMenuButton = nullptr;
    QLabel *m_planSummary = nullptr;

    QLineEdit *m_searchEdit = nullptr;
    QTreeWidget *m_libraryTree = nullptr;
    QPushButton *m_favButton = nullptr;
    QPushButton *m_fillExpectedButton = nullptr;
    QLabel *m_sendPreview = nullptr;
    QLabel *m_replyPreview = nullptr;
    QLabel *m_matchHint = nullptr;
    QListWidget *m_playlist = nullptr;
    QPushButton *m_addToPlaylist = nullptr;
    QPushButton *m_playlistUp = nullptr;
    QPushButton *m_playlistDown = nullptr;
    QPushButton *m_playlistRemove = nullptr;
    QPushButton *m_playlistClear = nullptr;

    TestConfigPanel *m_configPanel = nullptr;
    QSpinBox *m_intervalSpin = nullptr;
    QRadioButton *m_stopCountRadio = nullptr;
    QRadioButton *m_stopDurationRadio = nullptr;
    QSpinBox *m_countSpin = nullptr;
    QComboBox *m_countUnit = nullptr;
    QSpinBox *m_durationSpin = nullptr;
    QComboBox *m_durationUnit = nullptr;
    QRadioButton *m_detectRadio = nullptr;
    QRadioButton *m_stressRadio = nullptr;
    QComboBox *m_timeoutModeCombo = nullptr;
    QSpinBox *m_timeoutSpin = nullptr;
    QDoubleSpinBox *m_passMinSuccess = nullptr;
    QDoubleSpinBox *m_passMaxLoss = nullptr;

    StatusBadge *m_verdictBadge = nullptr;
    QElapsedTimer m_verdictClock;
    KpiTile *m_kpiSentMatch = nullptr;
    KpiTile *m_kpiSuccess = nullptr;
    KpiTile *m_kpiLoss = nullptr;
    KpiTile *m_kpiAvgResp = nullptr;
    QPushButton *m_liveSlotBtn = nullptr;
    QPushButton *m_liveChannelBtn = nullptr;
    QStackedWidget *m_liveStack = nullptr;
    QTableWidget *m_slotTable = nullptr;
    QTableWidget *m_channelTable = nullptr;
    QLabel *m_lastReplyLabel = nullptr;

    QCheckBox *m_fullLogCheck = nullptr;
    QPushButton *m_startButton = nullptr;
    QPushButton *m_pauseButton = nullptr;
    QPushButton *m_stopButton = nullptr;
    QLabel *m_stateLabel = nullptr;
    QProgressBar *m_progress = nullptr;
    QLabel *m_etaLabel = nullptr;
};
