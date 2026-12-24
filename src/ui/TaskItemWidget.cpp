#include "TaskItemWidget.h"
#include "VectorIcons.h"

#include <QContextMenuEvent>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

namespace lumina {

TaskItemWidget::TaskItemWidget(const Task& task, bool showListBadge, QWidget* parent)
    : QWidget(parent), m_task(task), m_showListBadge(showListBadge) {
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(hasMetadataRow() ? 72 : 52);
}

bool TaskItemWidget::hasMetadataRow() const {
    return m_task.dueDate.isValid()
        || !m_task.subtasks.isEmpty()
        || !m_task.tags.isEmpty()
        || m_task.pomodoroCount > 0
        || (m_showListBadge && m_task.listId > 0)
        || !m_task.notes.trimmed().isEmpty();
}

void TaskItemWidget::setSelected(bool selected) {
    if (m_selected != selected) {
        m_selected = selected;
        update();
    }
}

void TaskItemWidget::applyTheme(const ThemePalette& palette) {
    m_palette = palette;
    update();
}

QSize TaskItemWidget::sizeHint() const {
    return QSize(360, hasMetadataRow() ? 72 : 52);
}

QRectF TaskItemWidget::checkHitRect() const {
    const qreal cy = hasMetadataRow() ? 24.0 : height() * 0.5;
    return QRectF(8, cy - 16, 36, 32);
}

QRectF TaskItemWidget::starHitRect() const {
    const qreal cy = hasMetadataRow() ? 24.0 : height() * 0.5;
    return QRectF(width() - 42, cy - 16, 32, 32);
}

QColor TaskItemWidget::priorityColor() const {
    switch (m_task.priority) {
        case Priority::High:   return m_palette.danger;
        case Priority::Medium: return m_palette.warning;
        case Priority::Low:    return m_palette.accent;
        case Priority::None:
        default:               return m_palette.textMuted;
    }
}

void TaskItemWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF cardRect = rect().adjusted(1, 1, -1, -1);

    // Card background & border
    QColor bg = m_palette.cardBg;
    QColor border = m_palette.cardBorder;
    qreal borderW = 1.0;

    if (m_selected) {
        bg = m_palette.cardSelectedBg;
        border = m_palette.cardSelectedBorder;
        borderW = 1.5;
    } else if (m_hovered) {
        bg = m_palette.cardHoverBg;
        border = m_palette.cardHoverBorder;
    }

    p.setBrush(bg);
    p.setPen(QPen(border, borderW));
    p.drawRoundedRect(cardRect, 12, 12);

    // Subtle left priority accent strip for active high/medium tasks
    if (!m_task.completed && (m_task.priority == Priority::High || m_task.priority == Priority::Medium)) {
        p.setPen(Qt::NoPen);
        p.setBrush(priorityColor());
        p.drawRoundedRect(QRectF(cardRect.left() + 3.5, cardRect.top() + 12, 3.0, cardRect.height() - 24), 1.5, 1.5);
    }

    // Circular Checkbox
    const qreal checkCenterY = hasMetadataRow() ? 24.0 : height() * 0.5;
    const QPointF checkCenter(26.0, checkCenterY);
    const qreal checkRadius = 9.5;
    const QRectF checkCircle(checkCenter.x() - checkRadius, checkCenter.y() - checkRadius,
                             checkRadius * 2.0, checkRadius * 2.0);

    if (m_task.completed) {
        p.setPen(Qt::NoPen);
        p.setBrush(m_palette.success);
        p.drawEllipse(checkCircle);
        VectorIcons::paint(p, IconKind::Check, checkCircle.adjusted(3, 3, -3, -3), Qt::white, 2.6);
    } else {
        QColor ringColor = priorityColor();
        if (m_hoverCheck) {
            QColor softFill = ringColor;
            softFill.setAlpha(38);
            p.setBrush(softFill);
        } else {
            p.setBrush(Qt::NoBrush);
        }
        p.setPen(QPen(ringColor, m_task.priority != Priority::None ? 2.0 : 1.7));
        p.drawEllipse(checkCircle);

        if (m_hoverCheck) {
            VectorIcons::paint(p, IconKind::Check, checkCircle.adjusted(3.5, 3.5, -3.5, -3.5), ringColor, 2.2);
        }
    }

    // Star button on right
    const QRectF starBox(width() - 34, checkCenterY - 8.5, 17, 17);
    if (m_task.starred) {
        VectorIcons::paint(p, IconKind::StarFilled, starBox, m_palette.starColor, 1.6);
    } else if (m_hovered || m_hoverStar || m_selected) {
        VectorIcons::paint(p, IconKind::Star, starBox,
                           m_hoverStar ? m_palette.starColor : m_palette.textMuted, 1.6);
    }

    // Priority subtle text badge on right (before star) for High priority
    int titleRight = width() - 46;
    if (!m_task.completed && m_task.priority == Priority::High) {
        const QString pTxt = QStringLiteral("高优");
        QFont pf = font();
        pf.setPixelSize(11);
        pf.setWeight(QFont::DemiBold);
        p.setFont(pf);
        const int pw = QFontMetrics(pf).horizontalAdvance(pTxt) + 14;
        const QRectF pRect(titleRight - pw - 4, checkCenterY - 10, pw, 20);
        p.setPen(Qt::NoPen);
        p.setBrush(m_palette.dangerSoft);
        p.drawRoundedRect(pRect, 6, 6);
        p.setPen(m_palette.danger);
        p.drawText(pRect, Qt::AlignCenter, pTxt);
        titleRight = static_cast<int>(pRect.left()) - 8;
    }

    // Task Title
    QFont titleFont = font();
    titleFont.setPixelSize(14);
    titleFont.setWeight(m_task.completed ? QFont::Normal : QFont::Medium);
    titleFont.setStrikeOut(m_task.completed);
    p.setFont(titleFont);
    p.setPen(m_task.completed ? m_palette.textMuted : m_palette.textPrimary);

    const int leftX = 48;
    const QRect titleRect(leftX, hasMetadataRow() ? 12 : 0,
                          qMax(40, titleRight - leftX),
                          hasMetadataRow() ? 24 : height());
    const QString elidedTitle = QFontMetrics(titleFont).elidedText(m_task.title, Qt::ElideRight, titleRect.width());
    p.drawText(titleRect, Qt::AlignVCenter | Qt::AlignLeft, elidedTitle);

    // Metadata Row
    if (!hasMetadataRow()) return;

    QFont metaFont = font();
    metaFont.setPixelSize(11);
    metaFont.setWeight(QFont::Normal);
    p.setFont(metaFont);
    QFontMetrics mfm(metaFont);

    int x = leftX;
    const int y = 41;
    const int pillH = 20;
    const int maxX = width() - 20;

    auto drawPill = [&](const QString& text, const QColor& fg, const QColor& pillBg,
                        bool hasIcon, IconKind iconKind, bool hasDot = false, const QColor& dotColor = QColor()) {
        const int iconW = (hasIcon ? 15 : 0) + (hasDot ? 11 : 0);
        const int textW = mfm.horizontalAdvance(text);
        const int totalW = textW + iconW + 14;
        if (x + totalW > maxX) return;

        const QRectF pr(x, y, totalW, pillH);
        if (pillBg.isValid()) {
            p.setPen(Qt::NoPen);
            p.setBrush(pillBg);
            p.drawRoundedRect(pr, 6, 6);
        }

        int cx = x + 7;
        if (hasIcon) {
            VectorIcons::paint(p, iconKind, QRectF(cx, y + 4, 12, 12), fg, 1.8);
            cx += 15;
        } else if (hasDot) {
            p.setPen(Qt::NoPen);
            p.setBrush(dotColor);
            p.drawEllipse(QPointF(cx + 3.5, y + pillH * 0.5), 3.3, 3.3);
            cx += 11;
        }

        p.setPen(fg);
        p.drawText(QRectF(cx, y, textW + 2, pillH), Qt::AlignVCenter | Qt::AlignLeft, text);
        x += totalW + 6;
    };

    // 1. Due date + reminder time
    if (m_task.dueDate.isValid()) {
        QString label = formatFriendlyDate(m_task.dueDate);
        if (!m_task.reminderTime.isEmpty()) {
            label += QStringLiteral(" ") + m_task.reminderTime;
        }
        QColor fg = m_palette.textSecondary;
        QColor pillBg = m_palette.tagBg;
        if (!m_task.completed && m_task.isOverdue()) {
            fg = m_palette.danger;
            pillBg = m_palette.dangerSoft;
        } else if (!m_task.completed && m_task.isDueToday()) {
            fg = m_palette.accentText;
            pillBg = m_palette.accentSoft;
        }
        drawPill(label, fg, pillBg, true, IconKind::Calendar);
    }

    // 2. Recurrence
    if (m_task.recurrence != Recurrence::None) {
        drawPill(recurrenceShortLabel(m_task.recurrence), m_palette.info, m_palette.infoSoft, true, IconKind::Repeat);
    }

    // 3. Subtask progress
    if (!m_task.subtasks.isEmpty()) {
        const int done = m_task.completedSubtaskCount();
        const int total = m_task.subtasks.size();
        const bool allDone = (done == total);
        drawPill(QStringLiteral("%1/%2").arg(done).arg(total),
                 allDone ? m_palette.success : m_palette.textSecondary,
                 allDone ? m_palette.successSoft : m_palette.tagBg,
                 true, IconKind::Subtask);
    }

    // 4. List pill (when showing cross-list view)
    if (m_showListBadge && m_task.listId > 0) {
        drawPill(m_task.listName, m_palette.textSecondary, m_palette.tagBg, false, IconKind::Inbox,
                 true, QColor(m_task.listColor));
    }

    // 5. Pomodoro count
    if (m_task.pomodoroCount > 0) {
        drawPill(QStringLiteral("专注 %1").arg(m_task.pomodoroCount),
                 m_palette.warning, m_palette.warningSoft, true, IconKind::Focus);
    }

    // 6. Tags (up to 3)
    int tagShown = 0;
    for (const QString& tag : m_task.tags) {
        if (tagShown >= 3) break;
        drawPill(QStringLiteral("#") + tag, m_palette.tagText, m_palette.tagBg, false, IconKind::Tag);
        ++tagShown;
    }

    // 7. Notes preview snippet if nothing else took the line
    if (x == leftX && !m_task.notes.trimmed().isEmpty()) {
        const QString snippet = m_task.notes.trimmed().simplified();
        p.setPen(m_palette.textMuted);
        p.drawText(QRect(x, y, maxX - x, pillH), Qt::AlignVCenter | Qt::AlignLeft,
                   mfm.elidedText(snippet, Qt::ElideRight, maxX - x));
    }
}

void TaskItemWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const QPointF pos = event->position();
#else
        const QPointF pos = event->localPos();
#endif
        if (checkHitRect().contains(pos)) {
            emit toggleCompletedRequested(m_task.id, !m_task.completed);
            return;
        }
        if (starHitRect().contains(pos)) {
            emit toggleStarredRequested(m_task.id, !m_task.starred);
            return;
        }
        emit selected(m_task.id);
    }
    QWidget::mousePressEvent(event);
}

void TaskItemWidget::mouseMoveEvent(QMouseEvent* event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPointF pos = event->position();
#else
    const QPointF pos = event->localPos();
#endif
    const bool hc = checkHitRect().contains(pos);
    const bool hs = starHitRect().contains(pos);
    if (hc != m_hoverCheck || hs != m_hoverStar) {
        m_hoverCheck = hc;
        m_hoverStar = hs;
        update();
    }
    QWidget::mouseMoveEvent(event);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void TaskItemWidget::enterEvent(QEnterEvent*) {
#else
void TaskItemWidget::enterEvent(QEvent*) {
#endif
    m_hovered = true;
    update();
}

void TaskItemWidget::leaveEvent(QEvent*) {
    m_hovered = false;
    m_hoverCheck = false;
    m_hoverStar = false;
    update();
}

void TaskItemWidget::contextMenuEvent(QContextMenuEvent* event) {
    emit selected(m_task.id);
    emit contextMenuRequested(m_task.id, event->globalPos());
}

} // namespace lumina
