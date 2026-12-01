#pragma once

#include <QApplication>
#include <QColor>
#include <QFile>
#include <QFont>
#include <QIcon>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QStyle>
#include <QWidget>

namespace AppStyle {

inline void repolish(QWidget *widget)
{
    if (!widget || !widget->style()) {
        return;
    }
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

inline QIcon tintedIcon(const QString &resourcePath, const QColor &color, int size = 16)
{
    const QIcon src(resourcePath);
    QPixmap pm = src.pixmap(size * 2, size * 2);
    if (pm.isNull()) {
        return src;
    }
    QPixmap tinted(pm.size());
    tinted.fill(Qt::transparent);
    QPainter p(&tinted);
    p.drawPixmap(0, 0, pm);
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(tinted.rect(), color);
    p.end();
    tinted.setDevicePixelRatio(2.0);
    return QIcon(tinted);
}

} // namespace AppStyle

// One shared palette for native controls, custom charts and dialogs.
inline void applyAppStyle(QApplication &app)
{
    app.setStyle(QStringLiteral("Fusion"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 10));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#f5f7fb"));
    palette.setColor(QPalette::WindowText, QColor("#0f172a"));
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::AlternateBase, QColor("#f8fafc"));
    palette.setColor(QPalette::Text, QColor("#0f172a"));
    palette.setColor(QPalette::Button, Qt::white);
    palette.setColor(QPalette::ButtonText, QColor("#0f172a"));
    palette.setColor(QPalette::Highlight, QColor("#2563eb"));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::PlaceholderText, QColor("#94a3b8"));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor("#94a3b8"));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#94a3b8"));
    app.setPalette(palette);

    QFile stylesheet(QStringLiteral(":/app.qss"));
    if (stylesheet.open(QIODevice::ReadOnly)) {
        app.setStyleSheet(QString::fromUtf8(stylesheet.readAll()));
    }
}
