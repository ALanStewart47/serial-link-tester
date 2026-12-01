#pragma once

#include <QFrame>
#include <QString>

class QLabel;

// Semantic pill badge with a subtle colored indicator dot.
class StatusBadge : public QFrame
{
    Q_OBJECT

public:
    enum class Tone
    {
        Neutral,
        Primary,
        Success,
        Warning,
        Error,
    };

    explicit StatusBadge(const QString &text = QString(), Tone tone = Tone::Neutral,
                         QWidget *parent = nullptr);

    void setStatus(const QString &text, Tone tone);
    void setText(const QString &text);
    void setTone(Tone tone);
    QString text() const;

private:
    QFrame *m_dot = nullptr;
    QLabel *m_label = nullptr;
    Tone m_tone = Tone::Neutral;
};
