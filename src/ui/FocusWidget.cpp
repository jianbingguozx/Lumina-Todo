#include "FocusWidget.h"
#include "VectorIcons.h"

#include <QHBoxLayout>
#include <QMenu>
#include <QVBoxLayout>

namespace lumina {

FocusWidget::FocusWidget(QWidget* parent) : QWidget(parent) {
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &FocusWidget::onTick);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    // Header
    m_pageTitle = new QLabel(QStringLiteral("专注番茄"), this);
    m_pageSub   = new QLabel(QStringLiteral("屏蔽干扰，一次只做好眼前最重要的一件事"), this);
    root->addWidget(m_pageTitle);
    root->addWidget(m_pageSub);

    root->addStretch(1);

    // Centered Hero Card
    auto* centerRow = new QHBoxLayout();
    centerRow->addStretch();

    m_card = new QWidget(this);
    m_card->setObjectName(QStringLiteral("focusCard"));
    m_card->setFixedWidth(440);
    auto* cardLay = new QVBoxLayout(m_card);
    cardLay->setContentsMargins(32, 28, 32, 28);
    cardLay->setSpacing(20);
    cardLay->setAlignment(Qt::AlignHCenter);

    // Mode switch pills inside sleek segmented track
    auto* modeBar = new QWidget(m_card);
    modeBar->setObjectName(QStringLiteral("focusModeBar"));
    auto* modeRow = new QHBoxLayout(modeBar);
    modeRow->setContentsMargins(4, 4, 4, 4);
    modeRow->setSpacing(4);
    auto makeModeBtn = [modeBar](const QString& text) {
        auto* b = new QPushButton(text, modeBar);
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedHeight(30);
        return b;
    };
    m_modeWorkBtn  = makeModeBtn(QStringLiteral("专注 25m"));
    m_modeShortBtn = makeModeBtn(QStringLiteral("短休 5m"));
    m_modeLongBtn  = makeModeBtn(QStringLiteral("长休 15m"));
    connect(m_modeWorkBtn, &QPushButton::clicked, this, [this]() { setMode(Mode::Work); });
    connect(m_modeShortBtn, &QPushButton::clicked, this, [this]() { setMode(Mode::ShortBreak); });
    connect(m_modeLongBtn, &QPushButton::clicked, this, [this]() { setMode(Mode::LongBreak); });
    modeRow->addWidget(m_modeWorkBtn, 1);
    modeRow->addWidget(m_modeShortBtn, 1);
    modeRow->addWidget(m_modeLongBtn, 1);
    cardLay->addWidget(modeBar);

    // Large circular progress ring
    auto* ringRow = new QHBoxLayout();
    ringRow->setAlignment(Qt::AlignCenter);
    m_ring = new ProgressRing(m_card);
    m_ring->setFixedSize(228, 228);
    m_ring->setStrokeWidth(10.0);
    m_ring->setTextSizes(44, 13);
    ringRow->addWidget(m_ring);
    cardLay->addLayout(ringRow);

    // Bound task pill (clickable to choose any active task!)
    m_taskBadge = new QWidget(m_card);
    m_taskBadge->setObjectName(QStringLiteral("boundTaskPill"));
    m_taskBadge->setFixedHeight(38);
    auto* tbLay = new QHBoxLayout(m_taskBadge);
    tbLay->setContentsMargins(10, 4, 8, 4);
    tbLay->setSpacing(6);

    m_taskPickBtn = new QPushButton(QStringLiteral("点击选择要专注的待办任务..."), m_taskBadge);
    m_taskPickBtn->setCursor(Qt::PointingHandCursor);
    m_taskPickBtn->setToolTip(QStringLiteral("点击从待办列表中选择专注任务"));
    connect(m_taskPickBtn, &QPushButton::clicked, this, &FocusWidget::showTaskPickerMenu);
    tbLay->addWidget(m_taskPickBtn, 1);

    m_unbindTaskBtn = new QPushButton(m_taskBadge);
    m_unbindTaskBtn->setCursor(Qt::PointingHandCursor);
    m_unbindTaskBtn->setFixedSize(22, 22);
    m_unbindTaskBtn->setVisible(false);
    m_unbindTaskBtn->setToolTip(QStringLiteral("取消绑定任务"));
    connect(m_unbindTaskBtn, &QPushButton::clicked, this, &FocusWidget::clearBoundTask);
    tbLay->addWidget(m_unbindTaskBtn);
    cardLay->addWidget(m_taskBadge);

    // Control buttons
    auto* ctrlRow = new QHBoxLayout();
    ctrlRow->setSpacing(12);
    ctrlRow->setAlignment(Qt::AlignCenter);

    m_startPauseBtn = new QPushButton(QStringLiteral("  开始专注"), m_card);
    m_startPauseBtn->setCursor(Qt::PointingHandCursor);
    m_startPauseBtn->setFixedSize(164, 42);
    connect(m_startPauseBtn, &QPushButton::clicked, this, &FocusWidget::toggleRun);
    ctrlRow->addWidget(m_startPauseBtn);

    m_resetBtn = new QPushButton(m_card);
    m_resetBtn->setCursor(Qt::PointingHandCursor);
    m_resetBtn->setFixedSize(42, 42);
    m_resetBtn->setToolTip(QStringLiteral("重置计时器"));
    connect(m_resetBtn, &QPushButton::clicked, this, &FocusWidget::resetTimer);
    ctrlRow->addWidget(m_resetBtn);

    cardLay->addLayout(ctrlRow);

    // Stats footer
    m_statsLabel = new QLabel(m_card);
    m_statsLabel->setAlignment(Qt::AlignCenter);
    cardLay->addWidget(m_statsLabel);

    centerRow->addWidget(m_card);
    centerRow->addStretch();
    root->addLayout(centerRow);
    root->addStretch(2);

    refreshDisplay();
}

void FocusWidget::applyTheme(const ThemePalette& palette) {
    m_palette = palette;

    m_pageTitle->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 24px; font-weight: 700; color: %1;").arg(palette.textPrimary.name()));
    m_pageSub->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 13px; color: %1;").arg(palette.textMuted.name()));

    m_card->setStyleSheet(QStringLiteral(
        "#focusCard { background: %1; border: 1px solid %2; border-radius: 20px; }"
        "#focusModeBar { background: %3; border-radius: 12px; }")
        .arg(palette.cardBg.name(), palette.cardBorder.name(), palette.inputBg.name()));

    m_taskBadge->setStyleSheet(QStringLiteral(
        "#boundTaskPill { background: %1; border-radius: 10px; }").arg(palette.inputBg.name()));
    m_taskPickBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; text-align: left; padding: 0 4px; "
        "font-size: 12px; font-weight: %1; color: %2; }"
        "QPushButton:hover { color: %3; }")
        .arg(m_boundTaskId > 0 ? QStringLiteral("600") : QStringLiteral("400"),
             m_boundTaskId > 0 ? palette.textPrimary.name() : palette.textMuted.name(),
             palette.accentText.name()));

    m_unbindTaskBtn->setIcon(VectorIcons::icon(IconKind::Close, 12, palette.textMuted, 1.8));
    m_unbindTaskBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; border-radius: 6px; }"
        "QPushButton:hover { background: %1; }").arg(palette.pillHoverBg.name()));

    m_resetBtn->setIcon(VectorIcons::icon(IconKind::Reset, 18, palette.textSecondary, 1.9));
    m_resetBtn->setIconSize(QSize(18, 18));
    m_resetBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; border: 1px solid %2; border-radius: 12px; }"
        "QPushButton:hover { background: %3; }")
        .arg(palette.pillBg.name(), palette.cardBorder.name(), palette.pillHoverBg.name()));

    m_statsLabel->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 12px; color: %1;").arg(palette.textMuted.name()));

    updateModeButtonStyles();
    refreshDisplay();
}

void FocusWidget::setAvailableTasks(const QVector<Task>& tasks) {
    m_availableTasks = tasks;
}

void FocusWidget::bindTask(const Task& task) {
    m_boundTaskId = task.id;
    m_boundTaskTitle = task.title;
    QString display = QStringLiteral("当前专注：%1").arg(task.title);
    if (display.length() > 28) display = display.left(27) + QStringLiteral("…");
    m_taskPickBtn->setText(display);
    m_taskPickBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; text-align: left; padding: 0 4px; "
        "font-size: 12px; font-weight: 600; color: %1; }"
        "QPushButton:hover { color: %2; }").arg(m_palette.textPrimary.name(), m_palette.accentText.name()));
    m_unbindTaskBtn->setVisible(true);
    if (!m_running && m_mode != Mode::Work) {
        setMode(Mode::Work);
    }
    refreshDisplay();
}

void FocusWidget::clearBoundTask() {
    m_boundTaskId = 0;
    m_boundTaskTitle.clear();
    m_taskPickBtn->setText(QStringLiteral("点击选择要专注的待办任务..."));
    m_taskPickBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; text-align: left; padding: 0 4px; "
        "font-size: 12px; font-weight: 400; color: %1; }"
        "QPushButton:hover { color: %2; }").arg(m_palette.textMuted.name(), m_palette.accentText.name()));
    m_unbindTaskBtn->setVisible(false);
    refreshDisplay();
}

void FocusWidget::showTaskPickerMenu() {
    QMenu menu(this);
    if (m_availableTasks.isEmpty()) {
        QAction* none = menu.addAction(QStringLiteral("暂无未完成的待办事项"));
        none->setEnabled(false);
    } else {
        for (const auto& t : m_availableTasks) {
            QString label = t.title;
            if (label.length() > 26) label = label.left(25) + QStringLiteral("…");
            QAction* act = menu.addAction(label);
            act->setCheckable(true);
            act->setChecked(t.id == m_boundTaskId);
            connect(act, &QAction::triggered, this, [this, t]() { bindTask(t); });
        }
        if (m_boundTaskId > 0) {
            menu.addSeparator();
            QAction* freeAct = menu.addAction(QStringLiteral("自由专注（不绑定任务）"));
            connect(freeAct, &QAction::triggered, this, &FocusWidget::clearBoundTask);
        }
    }
    menu.exec(m_taskBadge->mapToGlobal(QPoint(0, m_taskBadge->height() + 4)));
}

void FocusWidget::setCompletedTodayCount(int count) {
    m_sessionsToday = count;
    m_statsLabel->setText(QStringLiteral("今日已完成 %1 个专注番茄 · 累计 %2 分钟")
                          .arg(m_sessionsToday).arg(m_sessionsToday * 25));
}

void FocusWidget::setMode(Mode mode) {
    m_mode = mode;
    m_running = false;
    m_timer->stop();

    switch (mode) {
        case Mode::Work:       m_totalSeconds = 25 * 60; break;
        case Mode::ShortBreak: m_totalSeconds = 5 * 60; break;
        case Mode::LongBreak:  m_totalSeconds = 15 * 60; break;
    }
    m_remainingSeconds = m_totalSeconds;
    updateModeButtonStyles();
    refreshDisplay();
    emit statusChanged(false, QString(), m_boundTaskTitle);
}

void FocusWidget::toggleRun() {
    m_running = !m_running;
    if (m_running) {
        m_timer->start();
    } else {
        m_timer->stop();
    }
    refreshDisplay();

    const int mm = m_remainingSeconds / 60;
    const int ss = m_remainingSeconds % 60;
    const QString timeStr = QStringLiteral("%1:%2").arg(mm, 2, 10, QLatin1Char('0')).arg(ss, 2, 10, QLatin1Char('0'));
    emit statusChanged(m_running, timeStr, m_boundTaskTitle);
}

void FocusWidget::resetTimer() {
    m_running = false;
    m_timer->stop();
    m_remainingSeconds = m_totalSeconds;
    refreshDisplay();
    emit statusChanged(false, QString(), m_boundTaskTitle);
}

void FocusWidget::onTick() {
    if (m_remainingSeconds > 0) {
        --m_remainingSeconds;
    }
    refreshDisplay();

    const int mm = m_remainingSeconds / 60;
    const int ss = m_remainingSeconds % 60;
    const QString timeStr = QStringLiteral("%1:%2").arg(mm, 2, 10, QLatin1Char('0')).arg(ss, 2, 10, QLatin1Char('0'));

    if (m_remainingSeconds == 0) {
        m_running = false;
        m_timer->stop();
        const bool wasWork = (m_mode == Mode::Work);
        if (wasWork) {
            ++m_sessionsToday;
            setCompletedTodayCount(m_sessionsToday);
        }
        emit statusChanged(false, QString(), m_boundTaskTitle);
        emit focusSessionFinished(m_boundTaskId, wasWork);
        setMode(wasWork ? Mode::ShortBreak : Mode::Work);
        return;
    }

    emit statusChanged(true, timeStr, m_boundTaskTitle);
}

void FocusWidget::updateModeButtonStyles() {
    auto styleMode = [this](QPushButton* b, bool active) {
        if (active) {
            b->setStyleSheet(QStringLiteral(
                "QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 8px; "
                "font-size: 12px; font-weight: 600; }")
                .arg(m_palette.cardBg.name(), m_palette.accentText.name(), m_palette.cardBorder.name()));
        } else {
            b->setStyleSheet(QStringLiteral(
                "QPushButton { background: transparent; color: %1; border: none; border-radius: 8px; font-size: 12px; }"
                "QPushButton:hover { color: %2; }")
                .arg(m_palette.textSecondary.name(), m_palette.textPrimary.name()));
        }
    };
    styleMode(m_modeWorkBtn, m_mode == Mode::Work);
    styleMode(m_modeShortBtn, m_mode == Mode::ShortBreak);
    styleMode(m_modeLongBtn, m_mode == Mode::LongBreak);
}

void FocusWidget::refreshDisplay() {
    const int mm = m_remainingSeconds / 60;
    const int ss = m_remainingSeconds % 60;
    const QString timeStr = QStringLiteral("%1:%2")
        .arg(mm, 2, 10, QLatin1Char('0'))
        .arg(ss, 2, 10, QLatin1Char('0'));

    QString statusStr;
    if (m_running) {
        statusStr = (m_mode == Mode::Work) ? QStringLiteral("深度专注中") : QStringLiteral("轻松休息中");
    } else if (m_remainingSeconds < m_totalSeconds) {
        statusStr = QStringLiteral("已暂停");
    } else {
        statusStr = (m_mode == Mode::Work) ? QStringLiteral("准备开始专注") : QStringLiteral("准备休息片刻");
    }

    const qreal progress = (m_totalSeconds > 0)
                               ? (1.0 - static_cast<qreal>(m_remainingSeconds) / static_cast<qreal>(m_totalSeconds))
                               : 0.0;
    const QColor arcCol = (m_mode == Mode::Work) ? m_palette.accent : m_palette.success;
    const QColor trackCol = m_palette.mode == ThemeMode::Dark ? QColor("#252C3D") : QColor("#EAEFF5");

    m_ring->setColors(trackCol, arcCol, m_palette.textPrimary, m_palette.textMuted);
    m_ring->setProgress(m_running || m_remainingSeconds < m_totalSeconds ? progress : 1.0);
    m_ring->setCenterText(timeStr, statusStr);

    if (m_running) {
        m_startPauseBtn->setText(QStringLiteral("  暂停计时"));
        m_startPauseBtn->setIcon(VectorIcons::icon(IconKind::Pause, 15, Qt::white, 2.0));
        m_startPauseBtn->setStyleSheet(QStringLiteral(
            "QPushButton { background: %1; color: #FFFFFF; border: none; border-radius: 12px; "
            "font-size: 14px; font-weight: 600; }"
            "QPushButton:hover { background: %2; }")
            .arg(m_palette.warning.name(), QColor("#D97706").name()));
    } else {
        m_startPauseBtn->setText(m_remainingSeconds < m_totalSeconds
                                     ? QStringLiteral("  继续专注")
                                     : (m_mode == Mode::Work ? QStringLiteral("  开始专注") : QStringLiteral("  开始休息")));
        m_startPauseBtn->setIcon(VectorIcons::icon(IconKind::Play, 15, Qt::white, 2.0));
        m_startPauseBtn->setStyleSheet(QStringLiteral(
            "QPushButton { background: %1; color: #FFFFFF; border: none; border-radius: 12px; "
            "font-size: 14px; font-weight: 600; }"
            "QPushButton:hover { background: %2; }")
            .arg(arcCol.name(), m_palette.accentHover.name()));
    }
    m_startPauseBtn->setIconSize(QSize(15, 15));
    setCompletedTodayCount(m_sessionsToday);
}

} // namespace lumina
