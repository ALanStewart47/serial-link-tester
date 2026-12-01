#pragma once

#include <QColor>
#include <QString>
#include <QWidget>

// 紧凑型链路比率条：左侧指标名、右侧等宽百分比，下方 6px 圆角进度条。
class RateBar : public QWidget
{
    Q_OBJECT

public:
    explicit RateBar(const QString &caption, const QColor &fillColor, QWidget *parent = nullptr);

    // pct 取 0~100；传负值表示 N/A（不显示填充，文字显示 "N/A"）。
    void setRate(double pct);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_caption;
    QColor m_fill;
    double m_pct = 0.0;
    bool m_na = false;
};
