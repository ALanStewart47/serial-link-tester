#include "ui/StatusBadge.h"

#include "ui/AppStyle.h"

#include <QHBoxLayout>
#include <QLabel>

namespace {
QString badgeToneName(StatusBadge::Tone tone)
{
    switch (tone) {
    case StatusBadge::Tone::Primary:
        return QStringLiteral("primary");
    case StatusBadge::Tone::Success:
        return QStringLiteral("success");
    case StatusBadge::Tone::Warning:
        return QStringLiteral("warning");
    case StatusBadge::Tone::Error:
        return QStringLiteral("error");
    case StatusBadge::Tone::Neutral:
        return QStringLiteral("neutral");
    }
    return QStringLiteral("neutral");
}
} // namespace

StatusBadge::StatusBadge(const QString &text, Tone tone, QWidget *parent) : QFrame(parent)
{
    setProperty("role", QStringLiteral("badge"));
    setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

    auto *layout = new QHBoxLayout(this);
    layout->setSizeConstraint(QLayout::SetFixedSize);
    layout->setContentsMargins(10, 4, 10, 4);
    layout->setSpacing(6);

    m_dot = new QFrame(this);
    m_dot->setProperty("role", QStringLiteral("badgeDot"));

    m_label = new QLabel(text, this);
    m_label->setProperty("role", QStringLiteral("badgeText"));
    m_label->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);

    layout->addWidget(m_dot);
    layout->addWidget(m_label);

    setTone(tone);
}

void StatusBadge::setStatus(const QString &text, Tone tone)
{
    setText(text);
    setTone(tone);
}

void StatusBadge::setText(const QString &text)
{
    if (m_label->text() != text) {
        m_label->setText(text);
        m_label->updateGeometry();
        updateGeometry();
    }
}

void StatusBadge::setTone(Tone tone)
{
    const QString name = badgeToneName(tone);
    if (m_tone == tone && property("tone").toString() == name) {
        return;
    }
    m_tone = tone;
    setProperty("tone", name);
    m_dot->setProperty("tone", name);
    m_label->setProperty("tone", name);
    AppStyle::repolish(this);
    AppStyle::repolish(m_dot);
    AppStyle::repolish(m_label);
}

QString StatusBadge::text() const
{
    return m_label->text();
}
