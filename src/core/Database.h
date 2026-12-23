#pragma once

#include "Models.h"

#include <QColor>
#include <QMap>
#include <QSqlDatabase>
#include <QString>
#include <QVector>

namespace lumina {

class Database {
public:
    explicit Database(const QString& connectionName = QStringLiteral("lumina_main"));
    ~Database();

    bool init(const QString& dbPath, bool seedIfEmpty = true);
    void close();
    QString dbPath() const { return m_dbPath; }

    // Lists
    QVector<TaskList> getLists() const;
    int createList(const QString& name, const QString& color);
    bool updateList(int listId, const QString& name, const QString& color);
    bool deleteList(int listId);

    // Tasks
    int createTask(const Task& task);
    bool updateTask(const Task& task);
    bool deleteTask(int taskId);
    int restoreTask(const Task& task);
    Task getTaskById(int taskId) const;
    bool setTaskCompleted(int taskId, bool completed, int* spawnedNextTaskId = nullptr);
    bool setTaskStarred(int taskId, bool starred);
    bool incrementPomodoro(int taskId);
    int clearCompletedTasks();

    // Queries
    QVector<Task> queryTasks(SmartView view,
                             int listId,
                             const QString& searchText,
                             const QString& tagFilter,
                             bool includeCompleted,
                             SortOrder sortOrder) const;
    QVector<Task> getTasksForDate(const QDate& date, bool includeCompleted = true) const;
    QMap<QDate, QVector<QColor>> getMonthTaskIndicators(int year, int month) const;
    QVector<Task> getDueReminders(const QDate& date, const QString& hhmm) const;
    ViewCounts getViewCounts() const;
    QStringList getAllTags() const;

    // Subtasks
    QVector<Subtask> getSubtasks(int taskId) const;
    int createSubtask(int taskId, const QString& title, bool completed = false);
    bool updateSubtask(int subtaskId, const QString& title, bool completed);
    bool deleteSubtask(int subtaskId);

    // Settings
    QString getSetting(const QString& key, const QString& defaultValue = QString()) const;
    void setSetting(const QString& key, const QString& value);

    // Export / Import
    QByteArray exportToJson() const;
    bool importFromJson(const QByteArray& jsonData, int* importedTasksCount = nullptr, QString* errorMsg = nullptr);
    QString exportToMarkdown() const;

private:
    bool createSchema();
    void seedSampleData();
    Task taskFromQuery(class QSqlQuery& q, const QMap<int, TaskList>& listMap) const;
    QMap<int, TaskList> getListMap() const;

    QString m_connectionName;
    QString m_dbPath;
    QSqlDatabase m_db;
};

} // namespace lumina
