#include "ui/RateBar.h"

#include <QPainter>

RateBar::RateBar(const QString &caption, const QColor &fillColor, QWidget *parent)
    : QWidget(parent), m_caption(caption), m_fill(fillColor)
{
    setMinimumHeight(34);
    setMaximumHeight(40);
}

void RateBar::setRate(double pct)
{
    m_na = (pct < 0.0);
    m_pct = m_na ? 0.0 : qBound(0.0, pct, 100.0);
    update();
}

QSize RateBar::sizeHint() const
{
    return {240, 36};
}

void RateBar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QString text = m_na ? QStringLiteral("N/A") : QStringLiteral("%1%").arg(m_pct, 0, 'f', 2);

    QFont captionFont = font();
    captionFont.setPointSize(9);
    p.setFont(captionFont);
    p.setPen(QColor("#64748b"));
    p.drawText(QRect(0, 0, width() / 2 + 20, 20), Qt::AlignLeft | Qt::AlignVCenter, m_caption);

    QFont valueFont(QStringLiteral("Consolas"), 10, QFont::Bold);
    p.setFont(valueFont);
    p.setPen(QColor("#0f172a"));
    p.drawText(QRect(0, 0, width(), 20), Qt::AlignRight | Qt::AlignVCenter, text);

    const QRectF track(0, 24, width(), 6);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#e2e8f0"));
    p.drawRoundedRect(track, 3, 3);
    if (!m_na && m_pct > 0.0) {
        p.save();
        p.setClipRect(QRectF(0, 24, width() * m_pct / 100.0, 6));
        p.setBrush(m_fill);
        p.drawRoundedRect(track, 3, 3);
        p.restore();
    }
}
