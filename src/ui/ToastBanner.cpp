#include "ToastBanner.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QGraphicsDropShadowEffect>

namespace lumina {

ToastBanner::ToastBanner(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_StyledBackground, false);
    setVisible(false);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 10, 14, 10);
    layout->setSpacing(12);

    m_label = new QLabel(this);
    m_label->setStyleSheet(QStringLiteral("background: transparent; font-size: 13px;"));
    layout->addWidget(m_label);

    m_actionBtn = new QPushButton(this);
    m_actionBtn->setCursor(Qt::PointingHandCursor);
    m_actionBtn->setVisible(false);
    layout->addWidget(m_actionBtn);

    connect(m_actionBtn, &QPushButton::clicked, this, [this]() {
        m_timer->stop();
        hide();
        emit actionClicked();
    });

    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, &QWidget::hide);

    auto* shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(20);
    shadow->setOffset(0, 6);
    shadow->setColor(QColor(0, 0, 0, 48));
    setGraphicsEffect(shadow);
}

void ToastBanner::applyTheme(const ThemePalette& palette) {
    m_palette = palette;
    const QString textColor = palette.mode == ThemeMode::Dark ? QStringLiteral("#F8FAFC") : QStringLiteral("#FFFFFF");
    m_label->setStyleSheet(QStringLiteral("background: transparent; color: %1; font-size: 13px; font-weight: 500;").arg(textColor));
    m_actionBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: rgba(59, 130, 246, 0.22); color: #93C5FD; border: none; "
        "border-radius: 6px; padding: 4px 10px; font-size: 12px; font-weight: 600; }"
        "QPushButton:hover { background: rgba(59, 130, 246, 0.36); color: #DBEAFE; }"));
    update();
}

void ToastBanner::showMessage(const QString& text, const QString& actionText, int durationMs) {
    m_label->setText(text);
    if (!actionText.isEmpty()) {
        m_actionBtn->setText(actionText);
        m_actionBtn->setVisible(true);
    } else {
        m_actionBtn->setVisible(false);
    }
    adjustSize();
    repositionInParent();
    show();
    raise();
    m_timer->start(durationMs);
}

void ToastBanner::repositionInParent() {
    if (!parentWidget()) return;
    adjustSize();
    const int x = (parentWidget()->width() - width()) / 2;
    const int y = parentWidget()->height() - height() - 26;
    move(qMax(16, x), qMax(16, y));
}

void ToastBanner::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QColor bg = m_palette.mode == ThemeMode::Dark ? QColor("#242C3E") : QColor("#1E293B");
    const QColor border = m_palette.mode == ThemeMode::Dark ? QColor("#36415C") : QColor("#334155");
    p.setPen(QPen(border, 1.0));
    p.setBrush(bg);
    p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 11, 11);
}

} // namespace lumina
