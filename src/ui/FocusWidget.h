#pragma once

#include "ProgressRing.h"
#include "Theme.h"
#include "core/Models.h"

#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QWidget>

namespace lumina {

class FocusWidget : public QWidget {
    Q_OBJECT
public:
    explicit FocusWidget(QWidget* parent = nullptr);

    void applyTheme(const ThemePalette& palette);
    void setAvailableTasks(const QVector<Task>& tasks);
    void bindTask(const Task& task);
    void clearBoundTask();
    void setCompletedTodayCount(int count);

    bool isRunning() const { return m_running; }

signals:
    void statusChanged(bool running, const QString& timeText, const QString& taskTitle);
    void focusSessionFinished(int boundTaskId, bool wasWorkSession);

private:
    enum class Mode { Work = 0, ShortBreak = 1, LongBreak = 2 };

    void setMode(Mode mode);
    void toggleRun();
    void resetTimer();
    void onTick();
    void refreshDisplay();
    void updateModeButtonStyles();
    void showTaskPickerMenu();

    ThemePalette m_palette;
    QVector<Task> m_availableTasks;
    Mode m_mode = Mode::Work;
    int m_totalSeconds = 25 * 60;
    int m_remainingSeconds = 25 * 60;
    bool m_running = false;
    int m_boundTaskId = 0;
    QString m_boundTaskTitle;
    int m_sessionsToday = 0;

    QTimer* m_timer = nullptr;
    QLabel* m_pageTitle = nullptr;
    QLabel* m_pageSub = nullptr;
    QWidget* m_card = nullptr;

    QPushButton* m_modeWorkBtn = nullptr;
    QPushButton* m_modeShortBtn = nullptr;
    QPushButton* m_modeLongBtn = nullptr;

    ProgressRing* m_ring = nullptr;
    QWidget* m_taskBadge = nullptr;
    QPushButton* m_taskPickBtn = nullptr;
    QPushButton* m_unbindTaskBtn = nullptr;

    QPushButton* m_startPauseBtn = nullptr;
    QPushButton* m_resetBtn = nullptr;
    QLabel* m_statsLabel = nullptr;
};

} // namespace lumina
