#pragma once

#include <QFrame>
#include <QString>

class QLabel;

// Compact tabular KPI tile for summary counters and response timings.
class KpiTile : public QFrame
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

    explicit KpiTile(const QString &title = QString(), const QString &initialValue = QStringLiteral("0"),
                     bool subtle = false, QWidget *parent = nullptr);

    void setTitle(const QString &title);
    void setValue(const QString &value, const QString &unit = QString());
    void setTone(Tone tone);
    QLabel *valueLabel() const { return m_valueLabel; }

private:
    QLabel *m_titleLabel = nullptr;
    QLabel *m_valueLabel = nullptr;
    QLabel *m_unitLabel = nullptr;
};
