#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>

namespace lumina {

enum class Priority : int {
    None = 0,
    Low = 1,
    Medium = 2,
    High = 3
};

enum class Recurrence : int {
    None = 0,
    Daily = 1,
    Weekly = 2,
    Monthly = 3
};

enum class SmartView : int {
    Today = 0,
    Inbox = 1,
    Upcoming = 2,
    Starred = 3,
    All = 4,
    Calendar = 5,
    Focus = 6,
    Completed = 7,
    CustomList = 8
};

enum class SortOrder : int {
    Default = 0,      // Starred & Priority & Due Date
    PriorityDesc = 1,
    DueDateAsc = 2,
    CreatedDesc = 3
};

struct TaskList {
    int id = 0;
    QString name;
    QString color = "#3B82F6";
    int sortOrder = 0;
    int activeCount = 0;
};

struct Subtask {
    int id = 0;
    int taskId = 0;
    QString title;
    bool completed = false;
    int sortOrder = 0;
};

struct Task {
    int id = 0;
    QString title;
    QString notes;
    int listId = 0; // 0 = Inbox
    Priority priority = Priority::None;
    bool completed = false;
    bool starred = false;
    QDate dueDate;           // invalid if none
    QString reminderTime;    // "HH:mm" or empty
    Recurrence recurrence = Recurrence::None;
    QStringList tags;
    int pomodoroCount = 0;
    QDateTime createdAt;
    QDateTime completedAt;
    int sortOrder = 0;

    // Derived / hydrated metadata
    QVector<Subtask> subtasks;
    QString listName;
    QString listColor;

    bool isOverdue() const {
        return !completed && dueDate.isValid() && dueDate < QDate::currentDate();
    }

    bool isDueToday() const {
        return dueDate.isValid() && dueDate == QDate::currentDate();
    }

    int completedSubtaskCount() const {
        int count = 0;
        for (const auto& s : subtasks) {
            if (s.completed) ++count;
        }
        return count;
    }

    QDate nextRecurrenceDate() const {
        QDate base = dueDate.isValid() ? dueDate : QDate::currentDate();
        switch (recurrence) {
            case Recurrence::Daily:   return base.addDays(1);
            case Recurrence::Weekly:  return base.addDays(7);
            case Recurrence::Monthly: return base.addMonths(1);
            case Recurrence::None:
            default:                  return QDate();
        }
    }
};

struct ViewCounts {
    int today = 0;
    int todayCompleted = 0;
    int inbox = 0;
    int upcoming = 0;
    int starred = 0;
    int allActive = 0;
    int completed = 0;
};

inline QString priorityLabel(Priority p) {
    switch (p) {
        case Priority::High:   return QStringLiteral("高优先级");
        case Priority::Medium: return QStringLiteral("中优先级");
        case Priority::Low:    return QStringLiteral("低优先级");
        case Priority::None:
        default:               return QStringLiteral("无优先级");
    }
}

inline QString priorityShortLabel(Priority p) {
    switch (p) {
        case Priority::High:   return QStringLiteral("高");
        case Priority::Medium: return QStringLiteral("中");
        case Priority::Low:    return QStringLiteral("低");
        case Priority::None:
        default:               return QStringLiteral("无");
    }
}

inline QString recurrenceLabel(Recurrence r) {
    switch (r) {
        case Recurrence::Daily:   return QStringLiteral("每天重复");
        case Recurrence::Weekly:  return QStringLiteral("每周重复");
        case Recurrence::Monthly: return QStringLiteral("每月重复");
        case Recurrence::None:
        default:                  return QStringLiteral("不重复");
    }
}

inline QString recurrenceShortLabel(Recurrence r) {
    switch (r) {
        case Recurrence::Daily:   return QStringLiteral("每天");
        case Recurrence::Weekly:  return QStringLiteral("每周");
        case Recurrence::Monthly: return QStringLiteral("每月");
        case Recurrence::None:
        default:                  return QString();
    }
}

inline QString formatFriendlyDate(const QDate& date) {
    if (!date.isValid()) return QString();
    const QDate today = QDate::currentDate();
    const qint64 diff = today.daysTo(date);
    if (diff == 0)  return QStringLiteral("今天");
    if (diff == 1)  return QStringLiteral("明天");
    if (diff == 2)  return QStringLiteral("后天");
    if (diff == -1) return QStringLiteral("昨天");
    if (diff < -1)  return QStringLiteral("逾期 %1 天").arg(-diff);
    if (date.year() == today.year()) {
        return QStringLiteral("%1月%2日").arg(date.month()).arg(date.day());
    }
    return date.toString(QStringLiteral("yyyy/MM/dd"));
}

} // namespace lumina
