#include "ui/SettingsPage.h"
#include "ui_SettingsPage.h"

#include "core/AppConfig.h"
#include "core/LogManager.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QUrl>

QString SettingsPage::defaultLogDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/logs");
}

SettingsPage::SettingsPage(LogManager *log, QWidget *parent)
    : QWidget(parent), m_ui(new Ui::SettingsPage), m_log(log)
{
    m_ui->setupUi(this);
    m_dirEdit = m_ui->dirEdit;
    m_fullLogCheck = m_ui->fullLogCheck;
    m_hint = m_ui->hintLabel;

    m_ui->versionLabel->setText(
        QStringLiteral("串口测试工具 V%1 · Qt %2")
            .arg(QCoreApplication::applicationVersion(), QString::fromLatin1(qVersion())));

    QSettings s(AppConfig::Org(), AppConfig::App());
    const QString dir = s.value(AppConfig::Key::LogDir, defaultLogDir()).toString();
    const bool full = s.value(AppConfig::Key::FullLog, false).toBool();
    m_dirEdit->setText(dir);
    m_fullLogCheck->setChecked(full);
    m_log->setLogDir(dir);

    connect(m_ui->browseButton, &QPushButton::clicked, this, &SettingsPage::browseDir);
    connect(m_ui->openButton, &QPushButton::clicked, this, &SettingsPage::openDir);
    connect(m_dirEdit, &QLineEdit::editingFinished, this, &SettingsPage::onDirChanged);
    connect(m_fullLogCheck, &QCheckBox::toggled, this, &SettingsPage::onFullLogToggled);
}

SettingsPage::~SettingsPage()
{
    delete m_ui;
}

void SettingsPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    QSettings s(AppConfig::Org(), AppConfig::App());
    const QString dir = s.value(AppConfig::Key::LogDir, defaultLogDir()).toString();
    const bool full = s.value(AppConfig::Key::FullLog, false).toBool();
    const QSignalBlocker blocker(m_fullLogCheck);
    m_dirEdit->setText(dir);
    m_fullLogCheck->setChecked(full);
    m_log->setLogDir(dir);
}

void SettingsPage::browseDir()
{
    const QString dir =
        QFileDialog::getExistingDirectory(this, QStringLiteral("选择日志目录"), m_dirEdit->text());
    if (!dir.isEmpty()) {
        m_dirEdit->setText(dir);
        onDirChanged();
    }
}

void SettingsPage::openDir()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_dirEdit->text()));
}

void SettingsPage::onDirChanged()
{
    const QString dir = m_dirEdit->text().trimmed();
    m_log->setLogDir(dir);
    QSettings s(AppConfig::Org(), AppConfig::App());
    s.setValue(AppConfig::Key::LogDir, dir);
}

void SettingsPage::onFullLogToggled(bool on)
{
    QSettings s(AppConfig::Org(), AppConfig::App());
    s.setValue(AppConfig::Key::FullLog, on);
}
