#include "ui/SectionCard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

SectionCard::SectionCard(const QString &title, const QString &subtitle, QWidget *parent)
    : QFrame(parent)
{
    setProperty("role", QStringLiteral("card"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(10);

    m_headerLayout = new QHBoxLayout;
    m_headerLayout->setContentsMargins(0, 0, 0, 0);
    m_headerLayout->setSpacing(8);

    auto *titleCol = new QVBoxLayout;
    titleCol->setContentsMargins(0, 0, 0, 0);
    titleCol->setSpacing(2);

    m_titleLabel = new QLabel(title, this);
    m_titleLabel->setProperty("role", QStringLiteral("cardTitle"));

    m_subtitleLabel = new QLabel(subtitle, this);
    m_subtitleLabel->setProperty("role", QStringLiteral("muted"));
    m_subtitleLabel->setWordWrap(true);
    m_subtitleLabel->setVisible(!subtitle.isEmpty());

    titleCol->addWidget(m_titleLabel);
    titleCol->addWidget(m_subtitleLabel);

    m_headerLayout->addLayout(titleCol, 1);
    root->addLayout(m_headerLayout);

    m_bodyLayout = new QVBoxLayout;
    m_bodyLayout->setContentsMargins(0, 0, 0, 0);
    m_bodyLayout->setSpacing(8);
    root->addLayout(m_bodyLayout, 1);

    if (title.isEmpty() && subtitle.isEmpty()) {
        m_titleLabel->hide();
    }
}

void SectionCard::setTitle(const QString &title)
{
    m_titleLabel->setText(title);
    m_titleLabel->setVisible(!title.isEmpty());
}

void SectionCard::setSubtitle(const QString &subtitle)
{
    m_subtitleLabel->setText(subtitle);
    m_subtitleLabel->setVisible(!subtitle.isEmpty());
}

void SectionCard::addHeaderWidget(QWidget *widget)
{
    if (widget) {
        m_headerLayout->addWidget(widget, 0, Qt::AlignTop);
    }
}
