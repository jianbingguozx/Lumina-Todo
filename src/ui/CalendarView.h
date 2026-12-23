#pragma once

#include "Theme.h"
#include "core/Models.h"

#include <QColor>
#include <QDate>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

namespace lumina {

class CalendarGridWidget : public QWidget {
    Q_OBJECT
public:
    explicit CalendarGridWidget(QWidget* parent = nullptr);

    void applyTheme(const ThemePalette& palette);
    void setMonth(int year, int month);
    void setSelectedDate(const QDate& date);
    void setIndicators(const QMap<QDate, QVector<QColor>>& indicators);

    int year() const { return m_year; }
    int month() const { return m_month; }
    QDate selectedDate() const { return m_selectedDate; }

signals:
    void dateSelected(const QDate& date);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QDate dateAtPos(const QPoint& pos) const;
    QRectF cellRect(int row, int col) const;

    ThemePalette m_palette;
    int m_year = 2026;
    int m_month = 12;
    QDate m_selectedDate;
    QDate m_hoveredDate;
    QMap<QDate, QVector<QColor>> m_indicators;
};

class CalendarView : public QWidget {
    Q_OBJECT
public:
    explicit CalendarView(QWidget* parent = nullptr);

    void applyTheme(const ThemePalette& palette);
    void setMonthIndicators(int year, int month, const QMap<QDate, QVector<QColor>>& indicators);
    void setSelectedDayTasks(const QDate& date, const QVector<Task>& tasks, int selectedTaskId);

    int currentYear() const { return m_grid->year(); }
    int currentMonth() const { return m_grid->month(); }
    QDate selectedDate() const { return m_grid->selectedDate(); }

signals:
    void monthChanged(int year, int month);
    void dateSelected(const QDate& date);
    void quickAddForDate(const QString& title, const QDate& date);
    void taskSelected(int taskId);
    void taskToggleCompleted(int taskId, bool completed);
    void taskToggleStarred(int taskId, bool starred);
    void taskContextMenu(int taskId, const QPoint& globalPos);

private:
    void updateMonthLabel();
    void stepMonth(int delta);

    ThemePalette m_palette;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_monthLabel = nullptr;
    QPushButton* m_prevBtn = nullptr;
    QPushButton* m_todayBtn = nullptr;
    QPushButton* m_nextBtn = nullptr;
    QWidget* m_calendarCard = nullptr;
    CalendarGridWidget* m_grid = nullptr;

    QLabel* m_dayHeaderLabel = nullptr;
    QLineEdit* m_dayQuickAdd = nullptr;
    QWidget* m_tasksContainer = nullptr;
    QVBoxLayout* m_tasksLayout = nullptr;
    QLabel* m_emptyDayLabel = nullptr;
};

} // namespace lumina
