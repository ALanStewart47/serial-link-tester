#include "ui/KpiTile.h"

#include "ui/AppStyle.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace {
QString toneName(KpiTile::Tone tone)
{
    switch (tone) {
    case KpiTile::Tone::Primary:
        return QStringLiteral("primary");
    case KpiTile::Tone::Success:
        return QStringLiteral("success");
    case KpiTile::Tone::Warning:
        return QStringLiteral("warning");
    case KpiTile::Tone::Error:
        return QStringLiteral("error");
    case KpiTile::Tone::Neutral:
        return QStringLiteral("neutral");
    }
    return QStringLiteral("neutral");
}
} // namespace

KpiTile::KpiTile(const QString &title, const QString &initialValue, bool subtle, QWidget *parent)
    : QFrame(parent)
{
    setProperty("role", QStringLiteral("kpiTile"));
    setProperty("subtle", subtle);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 9, 12, 9);
    root->setSpacing(3);

    m_titleLabel = new QLabel(title, this);
    m_titleLabel->setProperty("role", QStringLiteral("kpiTitle"));
    root->addWidget(m_titleLabel);

    auto *valRow = new QHBoxLayout;
    valRow->setContentsMargins(0, 0, 0, 0);
    valRow->setSpacing(4);

    m_valueLabel = new QLabel(initialValue, this);
    m_valueLabel->setProperty("role", QStringLiteral("kpiValue"));
    m_valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    m_unitLabel = new QLabel(this);
    m_unitLabel->setProperty("role", QStringLiteral("kpiUnit"));
    m_unitLabel->hide();

    valRow->addWidget(m_valueLabel);
    valRow->addWidget(m_unitLabel, 0, Qt::AlignBaseline);
    valRow->addStretch(1);
    root->addLayout(valRow);
}

void KpiTile::setTitle(const QString &title)
{
    m_titleLabel->setText(title);
}

void KpiTile::setValue(const QString &value, const QString &unit)
{
    m_valueLabel->setText(value);
    m_unitLabel->setText(unit);
    m_unitLabel->setVisible(!unit.isEmpty());
}

void KpiTile::setTone(Tone tone)
{
    const QString name = toneName(tone);
    if (m_valueLabel->property("tone").toString() == name) {
        return;
    }
    m_valueLabel->setProperty("tone", name);
    AppStyle::repolish(m_valueLabel);
}
