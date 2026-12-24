#include "SidebarWidget.h"

#include <QContextMenuEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>

namespace lumina {

// -------------------- SidebarNavItem --------------------

SidebarNavItem::SidebarNavItem(const QString& title, QWidget* parent)
    : QWidget(parent), m_title(title) {
    setFixedHeight(36);
    setCursor(Qt::PointingHandCursor);
    setMouseTracking(true);
}

void SidebarNavItem::setIconMode(IconKind kind, const QColor& iconColor) {
    m_useDot = false;
    m_iconKind = kind;
    m_iconColor = iconColor;
    update();
}

void SidebarNavItem::setColorDotMode(const QColor& dotColor) {
    m_useDot = true;
    m_dotColor = dotColor;
    update();
}

void SidebarNavItem::setTitle(const QString& title) {
    m_title = title;
    update();
}

void SidebarNavItem::setCount(int count) {
    m_count = count;
    update();
}

void SidebarNavItem::setSelected(bool selected) {
    if (m_selected != selected) {
        m_selected = selected;
        update();
    }
}

void SidebarNavItem::applyTheme(const ThemePalette& palette) {
    m_palette = palette;
    update();
}

void SidebarNavItem::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = rect().adjusted(0, 1, 0, -1);
    if (m_selected) {
        p.setPen(Qt::NoPen);
        p.setBrush(m_palette.sidebarItemActive);
        p.drawRoundedRect(r, 9, 9);
    } else if (m_hovered) {
        p.setPen(Qt::NoPen);
        p.setBrush(m_palette.sidebarItemHover);
        p.drawRoundedRect(r, 9, 9);
    }

    // Left indicator: vector icon or colored dot
    if (m_useDot) {
        p.setPen(Qt::NoPen);
        p.setBrush(m_dotColor);
        p.drawEllipse(QPointF(19.0, height() * 0.5), 4.5, 4.5);
        if (m_selected) {
            p.setBrush(Qt::NoBrush);
            QColor ring = m_dotColor;
            ring.setAlpha(90);
            p.setPen(QPen(ring, 2.0));
            p.drawEllipse(QPointF(19.0, height() * 0.5), 7.0, 7.0);
        }
    } else {
        const QColor ic = m_selected ? m_palette.sidebarItemActiveText : m_iconColor;
        VectorIcons::paint(p, m_iconKind, QRectF(11, (height() - 16) * 0.5, 16, 16), ic, 1.85);
    }

    // Badge count on right
    int rightBound = width() - 10;
    if (m_count > 0) {
        const QString cntText = m_count > 99 ? QStringLiteral("99+") : QString::number(m_count);
        QFont bf = font();
        bf.setPixelSize(11);
        bf.setWeight(m_selected ? QFont::DemiBold : QFont::Medium);
        p.setFont(bf);

        QFontMetrics fm(bf);
        const int bw = qMax(20, fm.horizontalAdvance(cntText) + 12);
        const QRectF badgeRect(width() - bw - 8, (height() - 18) * 0.5, bw, 18);

        if (m_selected) {
            QColor soft = m_palette.accent;
            soft.setAlpha(m_palette.mode == ThemeMode::Dark ? 65 : 32);
            p.setPen(Qt::NoPen);
            p.setBrush(soft);
            p.drawRoundedRect(badgeRect, 9, 9);
            p.setPen(m_palette.sidebarItemActiveText);
        } else {
            p.setPen(m_palette.textMuted);
        }
        p.drawText(badgeRect, Qt::AlignCenter, cntText);
        rightBound = static_cast<int>(badgeRect.left()) - 6;
    }

    // Title
    QFont tf = font();
    tf.setPixelSize(13);
    tf.setWeight(m_selected ? QFont::DemiBold : QFont::Normal);
    p.setFont(tf);
    p.setPen(m_selected ? m_palette.sidebarItemActiveText : m_palette.textPrimary);

    const QRect textRect(36, 0, qMax(10, rightBound - 36), height());
    const QString elided = QFontMetrics(tf).elidedText(m_title, Qt::ElideRight, textRect.width());
    p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, elided);
}

void SidebarNavItem::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        emit clicked();
    }
    QWidget::mousePressEvent(event);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void SidebarNavItem::enterEvent(QEnterEvent*) {
#else
void SidebarNavItem::enterEvent(QEvent*) {
#endif
    m_hovered = true;
    update();
}

void SidebarNavItem::leaveEvent(QEvent*) {
    m_hovered = false;
    update();
}

void SidebarNavItem::contextMenuEvent(QContextMenuEvent* event) {
    emit contextMenuRequested(event->globalPos());
}

// -------------------- SidebarWidget --------------------

SidebarWidget::SidebarWidget(QWidget* parent) : QWidget(parent) {
    setFixedWidth(252);

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(14, 18, 14, 14);
    rootLayout->setSpacing(10);

    // Brand header
    auto* brandRow = new QHBoxLayout();
    brandRow->setContentsMargins(4, 0, 4, 4);
    brandRow->setSpacing(10);

    m_brandLogo = new QLabel(this);
    m_brandLogo->setFixedSize(34, 34);
    m_brandLogo->setPixmap(VectorIcons::appLogoPixmap(34, 2.0));
    brandRow->addWidget(m_brandLogo);

    auto* brandTextCol = new QVBoxLayout();
    brandTextCol->setContentsMargins(0, 0, 0, 0);
    brandTextCol->setSpacing(1);

    m_brandTitle = new QLabel(QStringLiteral("拾光待办"), this);
    m_brandSub = new QLabel(QStringLiteral("Lumina Todo"), this);
    brandTextCol->addWidget(m_brandTitle);
    brandTextCol->addWidget(m_brandSub);
    brandRow->addLayout(brandTextCol);
    brandRow->addStretch();
    rootLayout->addLayout(brandRow);

    // Search box
    auto* searchWrap = new QWidget(this);
    searchWrap->setFixedHeight(34);
    auto* searchLayout = new QHBoxLayout(searchWrap);
    searchLayout->setContentsMargins(0, 0, 0, 0);
    searchLayout->setSpacing(0);

    m_searchInput = new QLineEdit(searchWrap);
    m_searchInput->setPlaceholderText(QStringLiteral("搜索任务、备注或标签..."));
    m_searchInput->setClearButtonEnabled(true);
    m_searchInput->setFocusPolicy(Qt::ClickFocus);
    m_searchInput->setFixedHeight(34);
    m_searchInput->setTextMargins(24, 0, 4, 0);
    searchLayout->addWidget(m_searchInput);

    m_searchIconLabel = new QLabel(m_searchInput);
    m_searchIconLabel->setFixedSize(16, 16);
    m_searchIconLabel->move(10, 9);
    m_searchIconLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

    connect(m_searchInput, &QLineEdit::textChanged, this, &SidebarWidget::searchChanged);
    rootLayout->addWidget(searchWrap);

    // Scrollable nav content
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFrameShape(QFrame::NoFrame);

    auto* scrollContent = new QWidget(scroll);
    scrollContent->setStyleSheet(QStringLiteral("background: transparent;"));
    auto* navLayout = new QVBoxLayout(scrollContent);
    navLayout->setContentsMargins(0, 4, 2, 6);
    navLayout->setSpacing(2);

    auto makeSmartItem = [&](const QString& title, IconKind icon, const QColor& color, SmartView view) {
        auto* item = new SidebarNavItem(title, scrollContent);
        item->setIconMode(icon, color);
        connect(item, &SidebarNavItem::clicked, this, [this, view]() {
            emit viewSelected(view, 0);
        });
        navLayout->addWidget(item);
        return item;
    };

    m_navToday     = makeSmartItem(QStringLiteral("今日待办"), IconKind::Today, QColor("#3B82F6"), SmartView::Today);
    m_navInbox     = makeSmartItem(QStringLiteral("收件箱"),   IconKind::Inbox, QColor("#6366F1"), SmartView::Inbox);
    m_navUpcoming  = makeSmartItem(QStringLiteral("即将到来"), IconKind::Upcoming, QColor("#8B5CF6"), SmartView::Upcoming);
    m_navStarred   = makeSmartItem(QStringLiteral("重要星标"), IconKind::Star, QColor("#F59E0B"), SmartView::Starred);
    m_navAll       = makeSmartItem(QStringLiteral("全部任务"), IconKind::AllTasks, QColor("#0EA5E9"), SmartView::All);

    navLayout->addSpacing(8);
    m_navCalendar  = makeSmartItem(QStringLiteral("日历视图"), IconKind::Calendar, QColor("#10B981"), SmartView::Calendar);
    m_navFocus     = makeSmartItem(QStringLiteral("专注番茄"), IconKind::Focus, QColor("#EC4899"), SmartView::Focus);
    m_navCompleted = makeSmartItem(QStringLiteral("已完成"),   IconKind::Completed, QColor("#64748B"), SmartView::Completed);

    // Custom Lists header
    navLayout->addSpacing(14);
    auto* listHeaderRow = new QHBoxLayout();
    listHeaderRow->setContentsMargins(8, 0, 2, 4);
    m_listsHeader = new QLabel(QStringLiteral("我的清单"), scrollContent);
    listHeaderRow->addWidget(m_listsHeader);
    listHeaderRow->addStretch();

    m_addListBtn = new QPushButton(scrollContent);
    m_addListBtn->setFixedSize(24, 24);
    m_addListBtn->setCursor(Qt::PointingHandCursor);
    m_addListBtn->setToolTip(QStringLiteral("新建清单"));
    connect(m_addListBtn, &QPushButton::clicked, this, &SidebarWidget::addListRequested);
    listHeaderRow->addWidget(m_addListBtn);
    navLayout->addLayout(listHeaderRow);

    m_listsContainer = new QWidget(scrollContent);
    m_listsContainer->setStyleSheet(QStringLiteral("background: transparent;"));
    m_listsLayout = new QVBoxLayout(m_listsContainer);
    m_listsLayout->setContentsMargins(0, 0, 0, 0);
    m_listsLayout->setSpacing(2);
    navLayout->addWidget(m_listsContainer);
    navLayout->addStretch();

    scroll->setWidget(scrollContent);
    rootLayout->addWidget(scroll, 1);

    // Active Focus mini pill (hidden unless timer is running)
    m_focusMiniPill = new QPushButton(this);
    m_focusMiniPill->setCursor(Qt::PointingHandCursor);
    m_focusMiniPill->setFixedHeight(38);
    m_focusMiniPill->setVisible(false);
    connect(m_focusMiniPill, &QPushButton::clicked, this, &SidebarWidget::focusBannerClicked);
    rootLayout->addWidget(m_focusMiniPill);

    // Footer bar: theme switcher & backup menu
    auto* footerRow = new QHBoxLayout();
    footerRow->setContentsMargins(0, 4, 0, 0);
    footerRow->setSpacing(8);

    m_themeBtn = new QPushButton(this);
    m_themeBtn->setCursor(Qt::PointingHandCursor);
    m_themeBtn->setFixedHeight(34);
    m_themeBtn->setToolTip(QStringLiteral("切换深色/浅色主题 (Ctrl+Shift+D)"));
    connect(m_themeBtn, &QPushButton::clicked, this, &SidebarWidget::toggleThemeRequested);
    footerRow->addWidget(m_themeBtn, 1);

    m_backupBtn = new QPushButton(this);
    m_backupBtn->setCursor(Qt::PointingHandCursor);
    m_backupBtn->setFixedSize(34, 34);
    m_backupBtn->setToolTip(QStringLiteral("导出与备份"));
    connect(m_backupBtn, &QPushButton::clicked, this, &SidebarWidget::showBackupMenu);
    footerRow->addWidget(m_backupBtn);

    rootLayout->addLayout(footerRow);
}

void SidebarWidget::applyTheme(const ThemePalette& palette) {
    m_palette = palette;

    m_brandTitle->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 16px; font-weight: 700; color: %1;").arg(palette.textPrimary.name()));
    m_brandSub->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 11px; color: %1;").arg(palette.textMuted.name()));

    m_searchIconLabel->setPixmap(VectorIcons::pixmap(IconKind::Search, 14, palette.textMuted, 1.8));
    m_searchInput->setStyleSheet(QStringLiteral(
        "QLineEdit { background-color: %1; color: %2; border: 1px solid %3; border-radius: 9px; "
        "padding: 4px 8px; font-size: 12px; }"
        "QLineEdit:focus { border: 1px solid %4; background-color: %5; }")
        .arg(palette.cardBg.name(), palette.textPrimary.name(), palette.sidebarBorder.name(),
             palette.accent.name(), palette.cardBg.name()));

    m_listsHeader->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 11px; font-weight: 600; color: %1; letter-spacing: 0.5px;")
        .arg(palette.textMuted.name()));

    m_addListBtn->setIcon(VectorIcons::icon(IconKind::Plus, 14, palette.textSecondary, 2.0));
    m_addListBtn->setIconSize(QSize(14, 14));
    m_addListBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; border-radius: 6px; }"
        "QPushButton:hover { background: %1; }").arg(palette.sidebarItemHover.name()));

    const bool isDark = palette.mode == ThemeMode::Dark;
    m_themeBtn->setIcon(VectorIcons::icon(isDark ? IconKind::Sun : IconKind::Moon, 15, palette.textSecondary, 1.8));
    m_themeBtn->setIconSize(QSize(15, 15));
    m_themeBtn->setText(isDark ? QStringLiteral("  浅色模式") : QStringLiteral("  深色模式"));
    m_themeBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 9px; "
        "font-size: 12px; font-weight: 500; padding: 0 10px; text-align: center; }"
        "QPushButton:hover { background: %4; color: %5; }")
        .arg(palette.cardBg.name(), palette.textSecondary.name(), palette.sidebarBorder.name(),
             palette.sidebarItemHover.name(), palette.textPrimary.name()));

    m_backupBtn->setIcon(VectorIcons::icon(IconKind::Export, 15, palette.textSecondary, 1.8));
    m_backupBtn->setIconSize(QSize(15, 15));
    m_backupBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; border: 1px solid %2; border-radius: 9px; }"
        "QPushButton:hover { background: %3; }")
        .arg(palette.cardBg.name(), palette.sidebarBorder.name(), palette.sidebarItemHover.name()));

    m_focusMiniPill->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 10px; "
        "font-size: 12px; font-weight: 600; padding: 0 12px; text-align: left; }"
        "QPushButton:hover { background: %4; }")
        .arg(palette.accentSoft.name(), palette.accentText.name(), palette.accent.name(), palette.sidebarItemActive.name()));

    const QVector<SidebarNavItem*> fixedNavs = {
        m_navToday, m_navInbox, m_navUpcoming, m_navStarred,
        m_navAll, m_navCalendar, m_navFocus, m_navCompleted
    };
    for (auto* item : fixedNavs) {
        item->applyTheme(palette);
    }
    for (const auto& pair : m_listItems) {
        pair.second->applyTheme(palette);
    }
    update();
}

void SidebarWidget::updateCounts(const ViewCounts& counts) {
    m_navToday->setCount(counts.today);
    m_navInbox->setCount(counts.inbox);
    m_navUpcoming->setCount(counts.upcoming);
    m_navStarred->setCount(counts.starred);
    m_navAll->setCount(counts.allActive);
    m_navCompleted->setCount(counts.completed);
}

void SidebarWidget::setLists(const QVector<TaskList>& lists) {
    // Clear previous widgets immediately so no ghost widgets linger during repaint
    while (QLayoutItem* child = m_listsLayout->takeAt(0)) {
        if (QWidget* w = child->widget()) {
            w->hide();
            w->setParent(nullptr);
            w->deleteLater();
        }
        delete child;
    }
    m_listItems.clear();

    for (const auto& list : lists) {
        auto* item = new SidebarNavItem(list.name, m_listsContainer);
        item->setColorDotMode(QColor(list.color));
        item->setCount(list.activeCount);
        item->applyTheme(m_palette);

        const int id = list.id;
        connect(item, &SidebarNavItem::clicked, this, [this, id]() {
            emit viewSelected(SmartView::CustomList, id);
        });
        connect(item, &SidebarNavItem::contextMenuRequested, this, [this, id](const QPoint& pos) {
            QMenu menu(this);
            QAction* editAct = menu.addAction(QStringLiteral("编辑清单..."));
            QAction* delAct  = menu.addAction(QStringLiteral("删除清单"));
            QAction* chosen  = menu.exec(pos);
            if (chosen == editAct) emit editListRequested(id);
            else if (chosen == delAct) emit deleteListRequested(id);
        });

        m_listsLayout->addWidget(item);
        m_listItems.append(qMakePair(id, item));
    }

    rebuildSelectionStyles();
}

void SidebarWidget::setActiveSelection(SmartView view, int listId) {
    m_activeView = view;
    m_activeListId = listId;
    rebuildSelectionStyles();
}

void SidebarWidget::rebuildSelectionStyles() {
    m_navToday->setSelected(m_activeView == SmartView::Today);
    m_navInbox->setSelected(m_activeView == SmartView::Inbox);
    m_navUpcoming->setSelected(m_activeView == SmartView::Upcoming);
    m_navStarred->setSelected(m_activeView == SmartView::Starred);
    m_navAll->setSelected(m_activeView == SmartView::All);
    m_navCalendar->setSelected(m_activeView == SmartView::Calendar);
    m_navFocus->setSelected(m_activeView == SmartView::Focus);
    m_navCompleted->setSelected(m_activeView == SmartView::Completed);

    for (const auto& pair : m_listItems) {
        pair.second->setSelected(m_activeView == SmartView::CustomList && pair.first == m_activeListId);
    }
}

void SidebarWidget::focusSearch() {
    m_searchInput->setFocus();
    m_searchInput->selectAll();
}

void SidebarWidget::clearSearch() {
    m_searchInput->clear();
}

void SidebarWidget::setFocusBanner(bool running, const QString& timeText, const QString& taskTitle) {
    if (!running) {
        m_focusMiniPill->setVisible(false);
        return;
    }
    QString title = taskTitle.isEmpty() ? QStringLiteral("专注进行中") : taskTitle;
    if (title.length() > 12) title = title.left(11) + QStringLiteral("…");
    m_focusMiniPill->setIcon(VectorIcons::icon(IconKind::Focus, 15, m_palette.accent, 2.0));
    m_focusMiniPill->setText(QStringLiteral("  %1  %2").arg(timeText, title));
    m_focusMiniPill->setVisible(true);
}

void SidebarWidget::showBackupMenu() {
    QMenu menu(this);
    QAction* mdAct   = menu.addAction(QStringLiteral("导出为 Markdown 清单 (.md)"));
    QAction* jsonAct = menu.addAction(QStringLiteral("导出完整备份 (.json)"));
    menu.addSeparator();
    QAction* impAct  = menu.addAction(QStringLiteral("从 JSON 备份恢复导入..."));

    QAction* chosen = menu.exec(m_backupBtn->mapToGlobal(QPoint(0, -108)));
    if (chosen == mdAct) emit exportMarkdownRequested();
    else if (chosen == jsonAct) emit exportJsonRequested();
    else if (chosen == impAct) emit importJsonRequested();
}

void SidebarWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), m_palette.sidebarBg);
    p.setPen(QPen(m_palette.sidebarBorder, 1));
    p.drawLine(width() - 1, 0, width() - 1, height());
}

} // namespace lumina
