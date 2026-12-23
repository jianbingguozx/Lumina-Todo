#include "QuickAddBar.h"
#include "VectorIcons.h"

#include <QCalendarWidget>
#include <QDialog>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QVBoxLayout>
#include <QWidgetAction>

namespace lumina {

QuickAddBar::QuickAddBar(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(88);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 12, 14, 10);
    mainLayout->setSpacing(8);

    // Top row: plus icon + input + add button
    auto* topRow = new QHBoxLayout();
    topRow->setContentsMargins(0, 0, 0, 0);
    topRow->setSpacing(10);

    m_plusIcon = new QLabel(this);
    m_plusIcon->setFixedSize(20, 20);
    topRow->addWidget(m_plusIcon);

    m_titleInput = new QLineEdit(this);
    m_titleInput->setPlaceholderText(QStringLiteral("添加新待办事项，按 Enter 立即保存..."));
    m_titleInput->setFrame(false);
    m_titleInput->installEventFilter(this);
    connect(m_titleInput, &QLineEdit::returnPressed, this, &QuickAddBar::submit);
    topRow->addWidget(m_titleInput, 1);

    m_submitBtn = new QPushButton(QStringLiteral("添加"), this);
    m_submitBtn->setCursor(Qt::PointingHandCursor);
    m_submitBtn->setFixedHeight(30);
    m_submitBtn->setMinimumWidth(62);
    connect(m_submitBtn, &QPushButton::clicked, this, &QuickAddBar::submit);
    topRow->addWidget(m_submitBtn);

    mainLayout->addLayout(topRow);

    // Bottom row: metadata quick chips
    auto* chipRow = new QHBoxLayout();
    chipRow->setContentsMargins(28, 0, 0, 0);
    chipRow->setSpacing(8);

    auto makeChip = [this]() {
        auto* b = new QPushButton(this);
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedHeight(26);
        return b;
    };

    m_dateBtn = makeChip();
    m_priorityBtn = makeChip();
    m_listBtn = makeChip();
    m_starBtn = makeChip();

    connect(m_dateBtn, &QPushButton::clicked, this, &QuickAddBar::showDateMenu);
    connect(m_priorityBtn, &QPushButton::clicked, this, &QuickAddBar::showPriorityMenu);
    connect(m_listBtn, &QPushButton::clicked, this, &QuickAddBar::showListMenu);
    connect(m_starBtn, &QPushButton::clicked, this, [this]() {
        m_starred = !m_starred;
        updateChipLabels();
    });

    chipRow->addWidget(m_dateBtn);
    chipRow->addWidget(m_priorityBtn);
    chipRow->addWidget(m_listBtn);
    chipRow->addWidget(m_starBtn);
    chipRow->addStretch();

    mainLayout->addLayout(chipRow);
    updateChipLabels();
}

void QuickAddBar::applyTheme(const ThemePalette& palette) {
    m_palette = palette;

    m_plusIcon->setPixmap(VectorIcons::pixmap(IconKind::Plus, 18, m_focused ? palette.accent : palette.textMuted, 2.2));
    m_titleInput->setStyleSheet(QStringLiteral(
        "QLineEdit { background: transparent; border: none; color: %1; font-size: 14px; padding: 2px 0; }")
        .arg(palette.textPrimary.name()));

    m_submitBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background-color: %1; color: #FFFFFF; border: none; border-radius: 8px; "
        "font-size: 12px; font-weight: 600; padding: 0 14px; }"
        "QPushButton:hover { background-color: %2; }")
        .arg(palette.accent.name(), palette.accentHover.name()));

    updateChipLabels();
    update();
}

void QuickAddBar::setAvailableLists(const QVector<TaskList>& lists) {
    m_lists = lists;
    updateChipLabels();
}

void QuickAddBar::setDefaultContext(const QDate& defaultDue, int defaultListId, bool defaultStarred) {
    m_dueDate = defaultDue;
    m_listId = defaultListId;
    m_starred = defaultStarred;
    m_priority = Priority::None;
    updateChipLabels();
}

void QuickAddBar::focusInput() {
    m_titleInput->setFocus();
}

void QuickAddBar::submit() {
    const QString title = m_titleInput->text().trimmed();
    if (title.isEmpty()) {
        m_titleInput->setFocus();
        return;
    }

    Task draft;
    draft.title = title;
    draft.dueDate = m_dueDate;
    draft.priority = m_priority;
    draft.listId = m_listId;
    draft.starred = m_starred;
    draft.createdAt = QDateTime::currentDateTime();

    m_titleInput->clear();
    m_priority = Priority::None;
    updateChipLabels();

    emit taskSubmitted(draft);
}

void QuickAddBar::updateChipLabels() {
    const auto styleChip = [this](QPushButton* btn, bool active, const QColor& fg, const QColor& bg) {
        const QString bgStr = active ? bg.name() : m_palette.pillBg.name();
        const QString fgStr = active ? fg.name() : m_palette.textSecondary.name();
        const QString hoverStr = active ? bg.name() : m_palette.pillHoverBg.name();
        btn->setStyleSheet(QStringLiteral(
            "QPushButton { background-color: %1; color: %2; border: none; border-radius: 7px; "
            "font-size: 12px; font-weight: 500; padding: 0 10px; }"
            "QPushButton:hover { background-color: %3; }")
            .arg(bgStr, fgStr, hoverStr));
    };

    // Date chip
    if (m_dueDate.isValid()) {
        m_dateBtn->setText(QStringLiteral(" ") + formatFriendlyDate(m_dueDate));
        m_dateBtn->setIcon(VectorIcons::icon(IconKind::Calendar, 13, m_palette.accent, 1.8));
        styleChip(m_dateBtn, true, m_palette.accentText, m_palette.accentSoft);
    } else {
        m_dateBtn->setText(QStringLiteral(" 截止日期"));
        m_dateBtn->setIcon(VectorIcons::icon(IconKind::Calendar, 13, m_palette.textMuted, 1.8));
        styleChip(m_dateBtn, false, m_palette.textSecondary, m_palette.pillBg);
    }
    m_dateBtn->setIconSize(QSize(13, 13));

    // Priority chip
    QColor pFg = m_palette.textMuted;
    QColor pBg = m_palette.pillBg;
    bool pActive = m_priority != Priority::None;
    if (m_priority == Priority::High) { pFg = m_palette.danger; pBg = m_palette.dangerSoft; }
    else if (m_priority == Priority::Medium) { pFg = m_palette.warning; pBg = m_palette.warningSoft; }
    else if (m_priority == Priority::Low) { pFg = m_palette.accent; pBg = m_palette.accentSoft; }
    m_priorityBtn->setText(pActive ? QStringLiteral(" ") + priorityLabel(m_priority) : QStringLiteral(" 优先级"));
    m_priorityBtn->setIcon(VectorIcons::icon(IconKind::Flag, 13, pFg, 1.8));
    m_priorityBtn->setIconSize(QSize(13, 13));
    styleChip(m_priorityBtn, pActive, pFg, pBg);

    // List chip
    QString listTitle = QStringLiteral("收件箱");
    QColor listColor = m_palette.textSecondary;
    bool listActive = false;
    for (const auto& l : m_lists) {
        if (l.id == m_listId) {
            listTitle = l.name;
            listColor = QColor(l.color);
            listActive = true;
            break;
        }
    }
    m_listBtn->setText(QStringLiteral(" ") + listTitle);
    m_listBtn->setIcon(VectorIcons::icon(IconKind::Inbox, 13, listActive ? listColor : m_palette.textMuted, 1.8));
    m_listBtn->setIconSize(QSize(13, 13));
    styleChip(m_listBtn, listActive, listColor, m_palette.pillBg);

    // Star chip
    m_starBtn->setText(m_starred ? QStringLiteral(" 已星标") : QStringLiteral(" 重要"));
    m_starBtn->setIcon(VectorIcons::icon(m_starred ? IconKind::StarFilled : IconKind::Star, 13,
                                         m_starred ? m_palette.starColor : m_palette.textMuted, 1.8));
    m_starBtn->setIconSize(QSize(13, 13));
    styleChip(m_starBtn, m_starred, m_palette.warning, m_palette.warningSoft);
}

void QuickAddBar::showDateMenu() {
    QMenu menu(this);
    const QDate today = QDate::currentDate();
    const int daysToSat = (6 - today.dayOfWeek() + 7) % 7;
    const QDate weekend = today.addDays(daysToSat == 0 ? 7 : daysToSat);
    const int daysToMon = (8 - today.dayOfWeek()) % 7;
    const QDate nextMon = today.addDays(daysToMon == 0 ? 7 : daysToMon);

    QAction* aToday   = menu.addAction(QStringLiteral("今天 (%1)").arg(today.toString(QStringLiteral("MM/dd"))));
    QAction* aTom     = menu.addAction(QStringLiteral("明天 (%1)").arg(today.addDays(1).toString(QStringLiteral("MM/dd"))));
    QAction* aWeekend = menu.addAction(QStringLiteral("本周末 (%1)").arg(weekend.toString(QStringLiteral("MM/dd"))));
    QAction* aNextMon = menu.addAction(QStringLiteral("下周一 (%1)").arg(nextMon.toString(QStringLiteral("MM/dd"))));
    menu.addSeparator();

    // Embedded mini calendar
    auto* calAction = new QWidgetAction(&menu);
    auto* cal = new QCalendarWidget(&menu);
    cal->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    cal->setGridVisible(false);
    cal->setSelectedDate(m_dueDate.isValid() ? m_dueDate : today);
    cal->setFixedSize(268, 210);
    connect(cal, &QCalendarWidget::clicked, &menu, [this, &menu](const QDate& d) {
        m_dueDate = d;
        updateChipLabels();
        menu.close();
    });
    calAction->setDefaultWidget(cal);
    menu.addAction(calAction);

    menu.addSeparator();
    QAction* aClear = menu.addAction(QStringLiteral("清除截止日期"));

    QAction* chosen = menu.exec(m_dateBtn->mapToGlobal(QPoint(0, m_dateBtn->height() + 4)));
    if (chosen == aToday)        m_dueDate = today;
    else if (chosen == aTom)     m_dueDate = today.addDays(1);
    else if (chosen == aWeekend) m_dueDate = weekend;
    else if (chosen == aNextMon) m_dueDate = nextMon;
    else if (chosen == aClear)   m_dueDate = QDate();
    updateChipLabels();
}

void QuickAddBar::showPriorityMenu() {
    QMenu menu(this);
    QAction* aHigh = menu.addAction(VectorIcons::icon(IconKind::Flag, 14, m_palette.danger), QStringLiteral("高优先级"));
    QAction* aMed  = menu.addAction(VectorIcons::icon(IconKind::Flag, 14, m_palette.warning), QStringLiteral("中优先级"));
    QAction* aLow  = menu.addAction(VectorIcons::icon(IconKind::Flag, 14, m_palette.accent), QStringLiteral("低优先级"));
    QAction* aNone = menu.addAction(VectorIcons::icon(IconKind::Flag, 14, m_palette.textMuted), QStringLiteral("无优先级"));

    QAction* chosen = menu.exec(m_priorityBtn->mapToGlobal(QPoint(0, m_priorityBtn->height() + 4)));
    if (chosen == aHigh)      m_priority = Priority::High;
    else if (chosen == aMed)  m_priority = Priority::Medium;
    else if (chosen == aLow)  m_priority = Priority::Low;
    else if (chosen == aNone) m_priority = Priority::None;
    updateChipLabels();
}

void QuickAddBar::showListMenu() {
    QMenu menu(this);
    QAction* inboxAct = menu.addAction(VectorIcons::icon(IconKind::Inbox, 14, m_palette.textSecondary), QStringLiteral("收件箱"));
    inboxAct->setData(0);
    if (!m_lists.isEmpty()) menu.addSeparator();
    for (const auto& l : m_lists) {
        QPixmap dot(12, 12);
        dot.fill(Qt::transparent);
        QPainter dp(&dot);
        dp.setRenderHint(QPainter::Antialiasing, true);
        dp.setPen(Qt::NoPen);
        dp.setBrush(QColor(l.color));
        dp.drawEllipse(2, 2, 8, 8);
        QAction* act = menu.addAction(QIcon(dot), l.name);
        act->setData(l.id);
    }

    QAction* chosen = menu.exec(m_listBtn->mapToGlobal(QPoint(0, m_listBtn->height() + 4)));
    if (chosen) {
        m_listId = chosen->data().toInt();
        updateChipLabels();
    }
}

bool QuickAddBar::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_titleInput) {
        if (event->type() == QEvent::FocusIn) {
            m_focused = true;
            m_plusIcon->setPixmap(VectorIcons::pixmap(IconKind::Plus, 18, m_palette.accent, 2.2));
            update();
        } else if (event->type() == QEvent::FocusOut) {
            m_focused = false;
            m_plusIcon->setPixmap(VectorIcons::pixmap(IconKind::Plus, 18, m_palette.textMuted, 2.2));
            update();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void QuickAddBar::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = rect().adjusted(1, 1, -1, -1);
    p.setBrush(m_palette.cardBg);
    p.setPen(QPen(m_focused ? m_palette.accent : m_palette.cardBorder, m_focused ? 1.5 : 1.0));
    p.drawRoundedRect(r, 14, 14);
}

} // namespace lumina
