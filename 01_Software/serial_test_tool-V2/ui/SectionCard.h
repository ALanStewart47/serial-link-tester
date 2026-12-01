#pragma once

#include <QFrame>
#include <QString>

class QHBoxLayout;
class QLabel;
class QVBoxLayout;

// Modern flat card container without border-crossing GroupBox titles.
class SectionCard : public QFrame
{
    Q_OBJECT

public:
    explicit SectionCard(const QString &title = QString(), const QString &subtitle = QString(),
                         QWidget *parent = nullptr);

    void setTitle(const QString &title);
    void setSubtitle(const QString &subtitle);
    void addHeaderWidget(QWidget *widget);
    QVBoxLayout *bodyLayout() const { return m_bodyLayout; }
    QHBoxLayout *headerLayout() const { return m_headerLayout; }

private:
    QLabel *m_titleLabel = nullptr;
    QLabel *m_subtitleLabel = nullptr;
    QHBoxLayout *m_headerLayout = nullptr;
    QVBoxLayout *m_bodyLayout = nullptr;
};
