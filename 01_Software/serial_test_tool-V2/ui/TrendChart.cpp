#include "ui/TrendChart.h"
#include "core/TestStatistics.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include <algorithm>

TrendChart::TrendChart(const QString &caption, const QColor &color, const QString &unit, QWidget *parent)
    : QWidget(parent), m_caption(caption), m_color(color), m_unit(unit)
{
    setMinimumHeight(136);
}

void TrendChart::setReferenceLine(double value, const QString &label, const QColor &color)
{
    m_hasRef = true;
    m_refValue = value;
    m_refLabel = label;
    m_refColor = color;
    update();
}

void TrendChart::clearReferenceLine()
{
    m_hasRef = false;
    update();
}

void TrendChart::addSample(double v)
{
    if (v < 0) {
        v = 0;
    }
    m_values.append(v);
    if (m_values.size() > kMaxPoints) {
        m_values.remove(0, m_values.size() - kMaxPoints);
    }
    update();
}

void TrendChart::clear()
{
    m_values.clear();
    update();
}

double TrendChart::maximumValue() const
{
    if (m_fixedMax > 0) {
        return m_fixedMax;
    }
    if (m_values.isEmpty()) {
        return 1.0;
    }
    const double floorVal = m_unit == QStringLiteral("ms") ? 0.001 : 1.0;
    return std::max(floorVal, *std::max_element(m_values.begin(), m_values.end()));
}

QString TrendChart::formatSampleValue(double v) const
{
    if (m_unit == QStringLiteral("ms")) {
        return TestStatistics::formatResponseUs(v * 1000.0);
    }
    if (m_unit == QStringLiteral("%")) {
        return QStringLiteral("%1%").arg(v, 0, 'f', 2);
    }
    return m_unit.isEmpty() ? QString::number(v, 'g', 4)
                            : QStringLiteral("%1%2").arg(v, 0, 'g', 4).arg(m_unit);
}

QString TrendChart::axisMaximumText() const
{
    const double maxV = maximumValue();
    if (m_unit == QStringLiteral("ms")) {
        return TestStatistics::formatResponseUs(maxV * 1000.0);
    }
    return m_unit.isEmpty() ? QString::number(maxV, 'g', 4)
                            : QStringLiteral("%1%2").arg(maxV, 0, 'g', 4).arg(m_unit);
}

void TrendChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QString top1 = axisMaximumText();
    const double maxV = maximumValue();
    const int left = qMax(50, p.fontMetrics().horizontalAdvance(top1) + 10);
    const int right = 10;
    const int top = 26;
    const int bottom = 14;
    const QRectF plot(left, top, qMax(10.0, double(width() - left - right)),
                      qMax(10.0, double(height() - top - bottom)));

    // 标题与当前采样读数
    QFont headerFont = font();
    headerFont.setPointSize(9);
    p.setFont(headerFont);
    p.setPen(QColor("#64748b"));
    p.drawText(QRectF(left, 2, plot.width(), 18), Qt::AlignLeft | Qt::AlignVCenter, m_caption);

    if (!m_values.isEmpty()) {
        QFont valFont(QStringLiteral("Consolas"), 9, QFont::Bold);
        p.setFont(valFont);
        p.setPen(m_color);
        p.drawText(QRectF(left, 2, plot.width(), 18), Qt::AlignRight | Qt::AlignVCenter,
                   formatSampleValue(m_values.last()));
    }

    // 绘图区柔和圆角底板
    p.setPen(QColor("#e2e8f0"));
    p.setBrush(QColor("#f8fafc"));
    p.drawRoundedRect(plot, 6, 6);

    // 水平虚线网格（50% 与 100% 附近）
    QPen gridPen(QColor("#e2e8f0"));
    gridPen.setStyle(Qt::DashLine);
    p.setPen(gridPen);
    const double midY = plot.top() + plot.height() * 0.5;
    p.drawLine(QPointF(plot.left() + 1, midY), QPointF(plot.right() - 1, midY));

    // y 轴刻度文字
    QFont axisFont = font();
    axisFont.setPointSize(8);
    p.setFont(axisFont);
    p.setPen(QColor("#94a3b8"));
    p.drawText(QRectF(0, top - 4, left - 6, 14), Qt::AlignRight | Qt::AlignVCenter, top1);
    p.drawText(QRectF(0, plot.bottom() - 8, left - 6, 14), Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("0"));

    // 参考阈值虚线（如 99% 合格线）
    if (m_hasRef && maxV > 0.0 && m_refValue >= 0.0 && m_refValue <= maxV) {
        const double refY = plot.bottom() - plot.height() * (m_refValue / maxV);
        QPen refPen(m_refColor);
        refPen.setStyle(Qt::DashLine);
        refPen.setWidthF(1.2);
        p.setPen(refPen);
        p.drawLine(QPointF(plot.left() + 1, refY), QPointF(plot.right() - 1, refY));
        if (!m_refLabel.isEmpty()) {
            p.drawText(QRectF(plot.left() + 6, refY - 14, plot.width() - 12, 13),
                       Qt::AlignLeft | Qt::AlignBottom, m_refLabel);
        }
    }

    // 面积填充 + 折线 + 末尾圆点
    if (m_values.size() >= 2) {
        const int n = m_values.size();
        QPolygonF poly;
        poly.reserve(n);
        for (int i = 0; i < n; ++i) {
            const double x = plot.left() + plot.width() * i / (n - 1);
            const double y = plot.bottom() - plot.height() * (m_values[i] / maxV);
            poly << QPointF(x, qBound(plot.top() + 1, y, plot.bottom() - 1));
        }

        QPainterPath areaPath;
        areaPath.moveTo(poly.first().x(), plot.bottom() - 1);
        for (const QPointF &pt : poly) {
            areaPath.lineTo(pt);
        }
        areaPath.lineTo(poly.last().x(), plot.bottom() - 1);
        areaPath.closeSubpath();

        QLinearGradient grad(0, plot.top(), 0, plot.bottom());
        QColor topCol = m_color;
        topCol.setAlpha(60);
        QColor botCol = m_color;
        botCol.setAlpha(6);
        grad.setColorAt(0.0, topCol);
        grad.setColorAt(1.0, botCol);
        p.setPen(Qt::NoPen);
        p.setBrush(grad);
        p.drawPath(areaPath);

        p.setBrush(Qt::NoBrush);
        QPen pen(m_color);
        pen.setWidthF(1.8);
        p.setPen(pen);
        p.drawPolyline(poly);

        p.setBrush(m_color);
        p.setPen(QPen(Qt::white, 1.5));
        p.drawEllipse(poly.last(), 3.8, 3.8);
    } else if (m_values.size() == 1) {
        const double y =
            qBound(plot.top() + 2, plot.bottom() - plot.height() * (m_values.first() / maxV), plot.bottom() - 2);
        p.setBrush(m_color);
        p.setPen(QPen(Qt::white, 1.5));
        p.drawEllipse(QPointF(plot.left() + plot.width() * 0.5, y), 4.0, 4.0);
    } else {
        p.setPen(QColor("#94a3b8"));
        p.setFont(headerFont);
        p.drawText(plot, Qt::AlignCenter, QStringLiteral("测试开始后显示趋势"));
    }
}
