#pragma once

#include "Theme.h"
#include "core/Models.h"

#include <QEnterEvent>
#include <QWidget>

namespace lumina {

class TaskItemWidget : public QWidget {
    Q_OBJECT
public:
    explicit TaskItemWidget(const Task& task, bool showListBadge, QWidget* parent = nullptr);

    int taskId() const { return m_task.id; }
    const Task& task() const { return m_task; }
    void setSelected(bool selected);
    void applyTheme(const ThemePalette& palette);

    QSize sizeHint() const override;

signals:
    void selected(int taskId);
    void toggleCompletedRequested(int taskId, bool newCompleted);
    void toggleStarredRequested(int taskId, bool newStarred);
    void contextMenuRequested(int taskId, const QPoint& globalPos);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent* event) override;
#else
    void enterEvent(QEvent* event) override;
#endif
    void leaveEvent(QEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    bool hasMetadataRow() const;
    QRectF checkHitRect() const;
    QRectF starHitRect() const;
    QColor priorityColor() const;

    Task m_task;
    bool m_showListBadge = true;
    bool m_selected = false;
    bool m_hovered = false;
    bool m_hoverCheck = false;
    bool m_hoverStar = false;
    ThemePalette m_palette;
};

} // namespace lumina
