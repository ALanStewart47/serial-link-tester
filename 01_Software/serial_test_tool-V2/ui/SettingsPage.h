#pragma once

#include <QWidget>

class LogManager;
class QCheckBox;
class QLabel;
class QLineEdit;
class QShowEvent;

namespace Ui {
class SettingsPage;
}

// 软件设置与版本信息页：日志目录、全量日志开关，持久化到 QSettings 并实时应用到 LogManager。
class SettingsPage : public QWidget
{
    Q_OBJECT

public:
    SettingsPage(LogManager *log, QWidget *parent = nullptr);
    ~SettingsPage() override;

    static QString defaultLogDir();

protected:
    void showEvent(QShowEvent *event) override;

private slots:
    void browseDir();
    void openDir();
    void onDirChanged();
    void onFullLogToggled(bool on);

private:
    Ui::SettingsPage *m_ui = nullptr;
    LogManager *m_log = nullptr;
    QLineEdit *m_dirEdit = nullptr;
    QCheckBox *m_fullLogCheck = nullptr;
    QLabel *m_hint = nullptr;
};
