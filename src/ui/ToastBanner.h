#pragma once

#include "Theme.h"

#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QWidget>

namespace lumina {

class ToastBanner : public QWidget {
    Q_OBJECT
public:
    explicit ToastBanner(QWidget* parent = nullptr);

    void applyTheme(const ThemePalette& palette);
    void showMessage(const QString& text, const QString& actionText = QString(), int durationMs = 4500);
    void repositionInParent();

signals:
    void actionClicked();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    ThemePalette m_palette;
    QLabel* m_label = nullptr;
    QPushButton* m_actionBtn = nullptr;
    QTimer* m_timer = nullptr;
};

} // namespace lumina
