#pragma once

#include <QColor>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QRectF>

namespace lumina {

enum class IconKind {
    Today,
    Inbox,
    Upcoming,
    Star,
    StarFilled,
    AllTasks,
    Calendar,
    Focus,
    Completed,
    Search,
    Plus,
    Close,
    Trash,
    Flag,
    Repeat,
    Bell,
    Tag,
    Subtask,
    Sort,
    Sun,
    Moon,
    Inspector,
    Export,
    Import,
    Play,
    Pause,
    Reset,
    ChevronLeft,
    ChevronRight,
    ChevronDown,
    Check,
    Edit,
    Clock,
    More
};

class VectorIcons {
public:
    static void paint(QPainter& p, IconKind kind, const QRectF& rect, const QColor& color, qreal strokeWidth = 1.75);
    static QPixmap pixmap(IconKind kind, int logicalSize, const QColor& color, qreal strokeWidth = 1.75, qreal dpr = 2.0);
    static QIcon icon(IconKind kind, int logicalSize, const QColor& color, qreal strokeWidth = 1.75);

    // App brand icon (squircle gradient + check mark)
    static QPixmap appLogoPixmap(int size, qreal dpr = 2.0);
    static QIcon appIcon();
};

} // namespace lumina
