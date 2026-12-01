#pragma once

#include <QColor>
#include <QString>
#include <QVector>
#include <QWidget>

// 轻量自绘折线图：带虚线网格、面积渐变填充、当前值标签与可选参考阈值线。
class TrendChart : public QWidget
{
    Q_OBJECT

public:
    explicit TrendChart(const QString &caption, const QColor &color, const QString &unit = QString(),
                        QWidget *parent = nullptr);

    void setFixedMax(double m)
    {
        m_fixedMax = m;
        update();
    } // >0 固定纵轴上限（如成功率 100）

    void setReferenceLine(double value, const QString &label = QString(),
                          const QColor &color = QColor("#d97706"));
    void clearReferenceLine();

    void addSample(double v); // 追加一个采样点
    void clear();             // 清空（新测试开始时）

    QString axisMaximumText() const;

    QSize sizeHint() const override { return {340, 150}; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    double maximumValue() const;
    QString formatSampleValue(double v) const;

    QString m_caption;
    QColor m_color;
    QString m_unit;
    double m_fixedMax = -1.0; // <=0 表示自动按数据最大值缩放
    bool m_hasRef = false;
    double m_refValue = 0.0;
    QString m_refLabel;
    QColor m_refColor = QColor("#d97706");
    QVector<double> m_values;
    static constexpr int kMaxPoints = 1200; // 超出后丢弃最旧的点
};
