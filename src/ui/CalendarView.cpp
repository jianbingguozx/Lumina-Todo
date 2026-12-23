#include "CalendarView.h"
#include "TaskItemWidget.h"
#include "VectorIcons.h"

#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>

namespace lumina {

// -------------------- CalendarGridWidget --------------------

CalendarGridWidget::CalendarGridWidget(QWidget* parent) : QWidget(parent) {
    const QDate today = QDate::currentDate();
    m_year = today.year();
    m_month = today.month();
    m_selectedDate = today;
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    setFixedHeight(284);
}

void CalendarGridWidget::applyTheme(const ThemePalette& palette) {
    m_palette = palette;
    update();
}

void CalendarGridWidget::setMonth(int year, int month) {
    m_year = year;
    m_month = month;
    update();
}

void CalendarGridWidget::setSelectedDate(const QDate& date) {
    m_selectedDate = date;
    m_year = date.year();
    m_month = date.month();
    update();
}

void CalendarGridWidget::setIndicators(const QMap<QDate, QVector<QColor>>& indicators) {
    m_indicators = indicators;
    update();
}

QRectF CalendarGridWidget::cellRect(int row, int col) const {
    const qreal headerH = 30.0;
    const qreal cellW = width() / 7.0;
    const qreal cellH = (height() - headerH) / 6.0;
    return QRectF(col * cellW, headerH + row * cellH, cellW, cellH);
}

QDate CalendarGridWidget::dateAtPos(const QPoint& pos) const {
    const qreal headerH = 30.0;
    if (pos.y() < headerH) return QDate();
    const qreal cellW = width() / 7.0;
    const qreal cellH = (height() - headerH) / 6.0;
    const int col = qBound(0, static_cast<int>(pos.x() / cellW), 6);
    const int row = qBound(0, static_cast<int>((pos.y() - headerH) / cellH), 5);

    const QDate firstOfMonth(m_year, m_month, 1);
    const int offset = firstOfMonth.dayOfWeek() - 1; // Monday = 0
    return firstOfMonth.addDays(row * 7 + col - offset);
}

void CalendarGridWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    static const QStringList weekdays = {
        QStringLiteral("一"), QStringLiteral("二"), QStringLiteral("三"),
        QStringLiteral("四"), QStringLiteral("五"), QStringLiteral("六"), QStringLiteral("日")
    };

    const qreal cellW = width() / 7.0;
    QFont wf = font();
    wf.setPixelSize(12);
    wf.setWeight(QFont::Medium);
    p.setFont(wf);
    p.setPen(m_palette.textMuted);

    for (int col = 0; col < 7; ++col) {
        p.drawText(QRectF(col * cellW, 0, cellW, 26), Qt::AlignCenter, weekdays[col]);
    }

    const QDate today = QDate::currentDate();
    const QDate firstOfMonth(m_year, m_month, 1);
    const int offset = firstOfMonth.dayOfWeek() - 1;

    QFont df = font();
    df.setPixelSize(13);

    for (int row = 0; row < 6; ++row) {
        for (int col = 0; col < 7; ++col) {
            const QDate d = firstOfMonth.addDays(row * 7 + col - offset);
            const bool inMonth = (d.month() == m_month);
            const bool isToday = (d == today);
            const bool isSelected = (d == m_selectedDate);
            const bool isHovered = (d == m_hoveredDate);

            const QRectF r = cellRect(row, col).adjusted(4, 2, -4, -2);

            if (isSelected) {
                p.setPen(QPen(m_palette.accent, 1.5));
                p.setBrush(m_palette.accentSoft);
                p.drawRoundedRect(r, 10, 10);
            } else if (isHovered) {
                p.setPen(Qt::NoPen);
                p.setBrush(m_palette.pillHoverBg);
                p.drawRoundedRect(r, 10, 10);
            }

            // Day number circle if today
            const QRectF numRect(r.center().x() - 13, r.top() + 3, 26, 22);
            if (isToday) {
                p.setPen(Qt::NoPen);
                p.setBrush(m_palette.accent);
                p.drawRoundedRect(numRect, 11, 11);
                df.setWeight(QFont::DemiBold);
                p.setFont(df);
                p.setPen(Qt::white);
            } else {
                df.setWeight(isSelected ? QFont::DemiBold : QFont::Normal);
                p.setFont(df);
                p.setPen(inMonth ? (isSelected ? m_palette.accentText : m_palette.textPrimary)
                                 : m_palette.textMuted);
            }
            p.drawText(numRect, Qt::AlignCenter, QString::number(d.day()));

            // Task dots below day number
            if (m_indicators.contains(d)) {
                const auto& dots = m_indicators.value(d);
                const int n = dots.size();
                const qreal spacing = 7.0;
                const qreal startX = r.center().x() - (n - 1) * spacing * 0.5;
                const qreal dotY = r.bottom() - 6.5;
                p.setPen(Qt::NoPen);
                for (int i = 0; i < n; ++i) {
                    p.setBrush(dots[i]);
                    p.drawEllipse(QPointF(startX + i * spacing, dotY), 2.3, 2.3);
                }
            }
        }
    }
}

void CalendarGridWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        const QDate d = dateAtPos(event->pos());
        if (d.isValid()) {
            m_selectedDate = d;
            update();
            emit dateSelected(d);
        }
    }
    QWidget::mousePressEvent(event);
}

void CalendarGridWidget::mouseMoveEvent(QMouseEvent* event) {
    const QDate d = dateAtPos(event->pos());
    if (d != m_hoveredDate) {
        m_hoveredDate = d;
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void CalendarGridWidget::leaveEvent(QEvent*) {
    m_hoveredDate = QDate();
    update();
}

// -------------------- CalendarView --------------------

CalendarView::CalendarView(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 18);
    root->setSpacing(14);

    // Header row
    auto* headerRow = new QHBoxLayout();
    m_titleLabel = new QLabel(QStringLiteral("日历视图"), this);
    headerRow->addWidget(m_titleLabel);
    headerRow->addStretch();

    m_monthLabel = new QLabel(this);
    headerRow->addWidget(m_monthLabel);
    headerRow->addSpacing(12);

    m_prevBtn = new QPushButton(this);
    m_prevBtn->setCursor(Qt::PointingHandCursor);
    m_prevBtn->setFixedSize(30, 30);
    connect(m_prevBtn, &QPushButton::clicked, this, [this]() { stepMonth(-1); });
    headerRow->addWidget(m_prevBtn);

    m_todayBtn = new QPushButton(QStringLiteral("今天"), this);
    m_todayBtn->setCursor(Qt::PointingHandCursor);
    m_todayBtn->setFixedHeight(30);
    connect(m_todayBtn, &QPushButton::clicked, this, [this]() {
        const QDate today = QDate::currentDate();
        m_grid->setSelectedDate(today);
        updateMonthLabel();
        emit monthChanged(today.year(), today.month());
        emit dateSelected(today);
    });
    headerRow->addWidget(m_todayBtn);

    m_nextBtn = new QPushButton(this);
    m_nextBtn->setCursor(Qt::PointingHandCursor);
    m_nextBtn->setFixedSize(30, 30);
    connect(m_nextBtn, &QPushButton::clicked, this, [this]() { stepMonth(1); });
    headerRow->addWidget(m_nextBtn);

    root->addLayout(headerRow);

    // Calendar Card
    m_calendarCard = new QWidget(this);
    m_calendarCard->setObjectName(QStringLiteral("calendarCard"));
    auto* calCardLay = new QVBoxLayout(m_calendarCard);
    calCardLay->setContentsMargins(12, 12, 12, 12);

    m_grid = new CalendarGridWidget(m_calendarCard);
    connect(m_grid, &CalendarGridWidget::dateSelected, this, [this](const QDate& d) {
        if (d.year() != m_grid->year() || d.month() != m_grid->month()) {
            m_grid->setMonth(d.year(), d.month());
            updateMonthLabel();
            emit monthChanged(d.year(), d.month());
        }
        emit dateSelected(d);
    });
    calCardLay->addWidget(m_grid);
    root->addWidget(m_calendarCard);

    // Selected day section header + quick add
    auto* dayRow = new QHBoxLayout();
    dayRow->setSpacing(10);
    m_dayHeaderLabel = new QLabel(this);
    dayRow->addWidget(m_dayHeaderLabel, 1);

    m_dayQuickAdd = new QLineEdit(this);
    m_dayQuickAdd->setPlaceholderText(QStringLiteral("+ 在所选日期快速添加待办，按 Enter 保存..."));
    m_dayQuickAdd->setFixedHeight(34);
    m_dayQuickAdd->setMinimumWidth(260);
    connect(m_dayQuickAdd, &QLineEdit::returnPressed, this, [this]() {
        const QString t = m_dayQuickAdd->text().trimmed();
        if (!t.isEmpty()) {
            m_dayQuickAdd->clear();
            emit quickAddForDate(t, m_grid->selectedDate());
        }
    });
    dayRow->addWidget(m_dayQuickAdd, 1);
    root->addLayout(dayRow);

    // Selected day task list
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFrameShape(QFrame::NoFrame);

    m_tasksContainer = new QWidget(scroll);
    m_tasksContainer->setStyleSheet(QStringLiteral("background: transparent;"));
    m_tasksLayout = new QVBoxLayout(m_tasksContainer);
    m_tasksLayout->setContentsMargins(0, 2, 4, 8);
    m_tasksLayout->setSpacing(8);

    m_emptyDayLabel = new QLabel(QStringLiteral("这一天还没有安排待办，放松一下或从上方添加新计划吧"), m_tasksContainer);
    m_emptyDayLabel->setAlignment(Qt::AlignCenter);
    m_emptyDayLabel->setFixedHeight(76);
    m_tasksLayout->addWidget(m_emptyDayLabel);
    m_tasksLayout->addStretch();

    scroll->setWidget(m_tasksContainer);
    root->addWidget(scroll, 1);

    updateMonthLabel();
}

void CalendarView::applyTheme(const ThemePalette& palette) {
    m_palette = palette;

    m_titleLabel->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 24px; font-weight: 700; color: %1;").arg(palette.textPrimary.name()));
    m_monthLabel->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 15px; font-weight: 600; color: %1;").arg(palette.textSecondary.name()));

    const QString navBtnStyle = QStringLiteral(
        "QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 8px; font-size: 12px; font-weight: 500; padding: 0 10px; }"
        "QPushButton:hover { background: %4; }")
        .arg(palette.cardBg.name(), palette.textPrimary.name(), palette.cardBorder.name(), palette.pillHoverBg.name());
    m_prevBtn->setIcon(VectorIcons::icon(IconKind::ChevronLeft, 15, palette.textSecondary, 2.0));
    m_nextBtn->setIcon(VectorIcons::icon(IconKind::ChevronRight, 15, palette.textSecondary, 2.0));
    m_prevBtn->setStyleSheet(navBtnStyle);
    m_todayBtn->setStyleSheet(navBtnStyle);
    m_nextBtn->setStyleSheet(navBtnStyle);

    m_calendarCard->setStyleSheet(QStringLiteral(
        "#calendarCard { background: %1; border: 1px solid %2; border-radius: 14px; }")
        .arg(palette.cardBg.name(), palette.cardBorder.name()));

    m_dayHeaderLabel->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 14px; font-weight: 600; color: %1;").arg(palette.textPrimary.name()));
    m_emptyDayLabel->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 13px; color: %1;").arg(palette.textMuted.name()));

    m_grid->applyTheme(palette);
    for (int i = 0; i < m_tasksLayout->count(); ++i) {
        if (auto* item = qobject_cast<TaskItemWidget*>(m_tasksLayout->itemAt(i)->widget())) {
            item->applyTheme(palette);
        }
    }
}

void CalendarView::setMonthIndicators(int year, int month, const QMap<QDate, QVector<QColor>>& indicators) {
    m_grid->setMonth(year, month);
    m_grid->setIndicators(indicators);
    updateMonthLabel();
}

void CalendarView::setSelectedDayTasks(const QDate& date, const QVector<Task>& tasks, int selectedTaskId) {
    static const QStringList cnWeekdays = {
        QString(), QStringLiteral("星期一"), QStringLiteral("星期二"), QStringLiteral("星期三"),
        QStringLiteral("星期四"), QStringLiteral("星期五"), QStringLiteral("星期六"), QStringLiteral("星期日")
    };
    const QString friendly = formatFriendlyDate(date);
    const QString dateFull = QStringLiteral("%1月%2日 %3").arg(date.month()).arg(date.day()).arg(cnWeekdays.value(date.dayOfWeek()));
    const QString prefix = (friendly == QStringLiteral("今天") || friendly == QStringLiteral("明天"))
                               ? QStringLiteral("%1 · %2").arg(friendly, dateFull)
                               : dateFull;
    m_dayHeaderLabel->setText(QStringLiteral("%1  (%2 项)").arg(prefix).arg(tasks.size()));

    // Clear existing task cards immediately to prevent ghost overlap
    for (int i = m_tasksLayout->count() - 1; i >= 0; --i) {
        QWidget* w = m_tasksLayout->itemAt(i)->widget();
        if (w && w != m_emptyDayLabel) {
            m_tasksLayout->removeWidget(w);
            w->hide();
            w->setParent(nullptr);
            w->deleteLater();
        }
    }

    m_emptyDayLabel->setVisible(tasks.isEmpty());
    int insertIdx = 0;
    for (const auto& t : tasks) {
        auto* card = new TaskItemWidget(t, true, m_tasksContainer);
        card->applyTheme(m_palette);
        card->setSelected(t.id == selectedTaskId);
        connect(card, &TaskItemWidget::selected, this, &CalendarView::taskSelected);
        connect(card, &TaskItemWidget::toggleCompletedRequested, this, &CalendarView::taskToggleCompleted);
        connect(card, &TaskItemWidget::toggleStarredRequested, this, &CalendarView::taskToggleStarred);
        connect(card, &TaskItemWidget::contextMenuRequested, this, &CalendarView::taskContextMenu);
        m_tasksLayout->insertWidget(insertIdx++, card);
    }
}

void CalendarView::updateMonthLabel() {
    m_monthLabel->setText(QStringLiteral("%1年 %2月").arg(m_grid->year()).arg(m_grid->month()));
}

void CalendarView::stepMonth(int delta) {
    const QDate next = QDate(m_grid->year(), m_grid->month(), 1).addMonths(delta);
    m_grid->setMonth(next.year(), next.month());
    updateMonthLabel();
    emit monthChanged(next.year(), next.month());
}

} // namespace lumina
