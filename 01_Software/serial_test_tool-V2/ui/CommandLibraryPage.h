#pragma once

#include <QWidget>

struct CommandItem;
class CommandLibrary;
class IByteTransport;
class StatusBadge;

class QLabel;
class QLineEdit;
class QPushButton;
class QTreeWidget;

// 指令库主从管理页：左侧树表搜索管理，右侧常驻指令详情与快速单发检查器。
class CommandLibraryPage : public QWidget
{
    Q_OBJECT

public:
    CommandLibraryPage(CommandLibrary *library, IByteTransport *transport, QWidget *parent = nullptr);

signals:
    void multichannelRequested();

private slots:
    void reload();
    void onSelectionChanged();
    void onSearchChanged();
    void addCommand();
    void copyCommand();
    void editCommand();
    void deleteCommand();
    void restoreDefaults();
    void importLibrary();
    void exportLibrary();
    void sendOnce();
    void fillExpectedFromLastRx();

private:
    void buildUi();
    void updateInspector(const CommandItem *item);
    QString selectedCommandId() const;

    CommandLibrary *m_library = nullptr;
    IByteTransport *m_transport = nullptr;
    QString m_pendingCommandId;

    QLineEdit *m_searchEdit = nullptr;
    QTreeWidget *m_tree = nullptr;
    QPushButton *m_addButton = nullptr;

    StatusBadge *m_inspectorBadge = nullptr;
    QLabel *m_inspectorName = nullptr;
    QLabel *m_inspectorId = nullptr;
    QLabel *m_inspectorSend = nullptr;
    QLabel *m_inspectorWire = nullptr;
    QLabel *m_inspectorReply = nullptr;
    QLabel *m_inspectorDesc = nullptr;

    QPushButton *m_sendButton = nullptr;
    QPushButton *m_fillExpectedButton = nullptr;
    QPushButton *m_copyButton = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
};
