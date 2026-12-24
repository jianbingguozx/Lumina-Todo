#include "Database.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <algorithm>

namespace lumina {

namespace {

QString joinTags(const QStringList& tags) {
    QStringList cleaned;
    QSet<QString> seen;
    for (const QString& raw : tags) {
        QString t = raw.trimmed();
        if (!t.isEmpty() && !seen.contains(t)) {
            seen.insert(t);
            cleaned.append(t);
        }
    }
    return cleaned.join(QStringLiteral(","));
}

QStringList splitTags(const QString& raw) {
    QStringList out;
    if (raw.trimmed().isEmpty()) return out;
    const QStringList parts = raw.split(QStringLiteral(","), Qt::SkipEmptyParts);
    for (const QString& p : parts) {
        QString t = p.trimmed();
        if (!t.isEmpty()) out.append(t);
    }
    return out;
}

} // namespace

Database::Database(const QString& connectionName)
    : m_connectionName(connectionName) {}

Database::~Database() {
    close();
}

bool Database::init(const QString& dbPath, bool seedIfEmpty) {
    m_dbPath = dbPath;
    if (dbPath != QStringLiteral(":memory:")) {
        QFileInfo fi(dbPath);
        QDir().mkpath(fi.absolutePath());
    }

    if (QSqlDatabase::contains(m_connectionName)) {
        m_db = QSqlDatabase::database(m_connectionName);
    } else {
        m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    }
    m_db.setDatabaseName(dbPath);
    if (!m_db.open()) {
        return false;
    }

    QSqlQuery pragma(m_db);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON;"));
    pragma.exec(QStringLiteral("PRAGMA journal_mode = WAL;"));

    if (!createSchema()) {
        return false;
    }

    if (seedIfEmpty && getSetting(QStringLiteral("initialized_v1")).isEmpty()) {
        QSqlQuery cnt(m_db);
        int taskCount = 0;
        if (cnt.exec(QStringLiteral("SELECT COUNT(*) FROM tasks")) && cnt.next()) {
            taskCount = cnt.value(0).toInt();
        }
        if (taskCount == 0) {
            seedSampleData();
        }
        setSetting(QStringLiteral("initialized_v1"), QStringLiteral("1"));
    }

    return true;
}

void Database::close() {
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_db = QSqlDatabase();
    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool Database::createSchema() {
    QSqlQuery q(m_db);
    const QStringList stmts = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS lists ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  name TEXT NOT NULL,"
            "  color TEXT NOT NULL DEFAULT '#3B82F6',"
            "  sort_order INTEGER DEFAULT 0"
            ");"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS tasks ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  title TEXT NOT NULL,"
            "  notes TEXT DEFAULT '',"
            "  list_id INTEGER DEFAULT 0,"
            "  priority INTEGER DEFAULT 0,"
            "  completed INTEGER DEFAULT 0,"
            "  starred INTEGER DEFAULT 0,"
            "  due_date TEXT DEFAULT '',"
            "  reminder_time TEXT DEFAULT '',"
            "  recurrence INTEGER DEFAULT 0,"
            "  tags TEXT DEFAULT '',"
            "  pomodoro_count INTEGER DEFAULT 0,"
            "  created_at TEXT NOT NULL,"
            "  completed_at TEXT DEFAULT '',"
            "  sort_order INTEGER DEFAULT 0"
            ");"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS subtasks ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  task_id INTEGER NOT NULL,"
            "  title TEXT NOT NULL,"
            "  completed INTEGER DEFAULT 0,"
            "  sort_order INTEGER DEFAULT 0,"
            "  FOREIGN KEY(task_id) REFERENCES tasks(id) ON DELETE CASCADE"
            ");"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS settings ("
            "  key TEXT PRIMARY KEY,"
            "  value TEXT"
            ");"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tasks_due ON tasks(due_date);"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tasks_list ON tasks(list_id);"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_subtasks_task ON subtasks(task_id);")
    };

    for (const QString& sql : stmts) {
        if (!q.exec(sql)) {
            return false;
        }
    }
    return true;
}

void Database::seedSampleData() {
    const int workId = createList(QStringLiteral("工作项目"), QStringLiteral("#4F46E5"));
    const int lifeId = createList(QStringLiteral("个人生活"), QStringLiteral("#0D9488"));
    const int studyId = createList(QStringLiteral("学习成长"), QStringLiteral("#8B5CF6"));

    const QDate today = QDate::currentDate();

    // 1. High-priority flagship task for Today with subtasks
    Task t1;
    t1.title = QStringLiteral("完成产品交互方案与设计评审");
    t1.notes = QStringLiteral("重点确认核心页面的视觉层次、深浅色对比度以及快捷键交互细节，整理反馈后同步给研发团队。");
    t1.listId = workId;
    t1.priority = Priority::High;
    t1.starred = true;
    t1.dueDate = today;
    t1.reminderTime = QStringLiteral("15:30");
    t1.tags = QStringList{QStringLiteral("深度工作"), QStringLiteral("评审")};
    t1.pomodoroCount = 2;
    const int id1 = createTask(t1);
    createSubtask(id1, QStringLiteral("梳理核心交互流程与信息架构"), true);
    createSubtask(id1, QStringLiteral("补充深色模式配色与边界状态规范"), true);
    createSubtask(id1, QStringLiteral("汇总团队评审意见并输出修改清单"), false);

    // 2. Daily recurring habit for Today
    Task t2;
    t2.title = QStringLiteral("每日 10 分钟复盘与明日三件事");
    t2.notes = QStringLiteral("记录今日最有成就感的一件事，规划明天最重要的 3 项高价值任务。");
    t2.listId = lifeId;
    t2.priority = Priority::Medium;
    t2.dueDate = today;
    t2.reminderTime = QStringLiteral("20:30");
    t2.recurrence = Recurrence::Daily;
    t2.tags = QStringList{QStringLiteral("习惯"), QStringLiteral("复盘")};
    const int id2 = createTask(t2);
    createSubtask(id2, QStringLiteral("清理收件箱中的临时灵感"), false);
    createSubtask(id2, QStringLiteral("排定明日时间块"), false);

    // 3. Personal task for Today
    Task t3;
    t3.title = QStringLiteral("预约年度体检与口腔常规检查");
    t3.notes = QStringLiteral("优先选择工作日上午时段，记得提前确认医保卡状态。");
    t3.listId = lifeId;
    t3.priority = Priority::Low;
    t3.dueDate = today;
    t3.tags = QStringList{QStringLiteral("健康")};
    createTask(t3);

    // 4. Study task for Tomorrow
    Task t4;
    t4.title = QStringLiteral("精读《设计心理学》第四章并做思维导图");
    t4.notes = QStringLiteral("关注「约束条件与反馈设计」章节，提炼 3 条可直接应用到日常工具设计的原则。");
    t4.listId = studyId;
    t4.priority = Priority::Medium;
    t4.dueDate = today.addDays(1);
    t4.tags = QStringList{QStringLiteral("阅读"), QStringLiteral("灵感")};
    createTask(t4);

    // 5. Upcoming Work task
    Task t5;
    t5.title = QStringLiteral("准备团队技术分享：构建高性能桌面应用");
    t5.notes = QStringLiteral("包含架构选型对比、本地数据库持久化实践以及 UI 绘制优化技巧。");
    t5.listId = workId;
    t5.priority = Priority::High;
    t5.starred = true;
    t5.dueDate = today.addDays(3);
    t5.tags = QStringList{QStringLiteral("分享"), QStringLiteral("技术")};
    const int id5 = createTask(t5);
    createSubtask(id5, QStringLiteral("撰写演讲提纲与关键案例"), true);
    createSubtask(id5, QStringLiteral("准备现场演示 Demo"), false);
    createSubtask(id5, QStringLiteral("控制节奏并进行一次完整彩排"), false);

    // 6. Inbox quick capture
    Task t6;
    t6.title = QStringLiteral("整理电脑下载目录与归档常用资料");
    t6.notes = QStringLiteral("保持工作空间清爽有序，删除冗余安装包。");
    t6.listId = 0;
    t6.priority = Priority::None;
    t6.tags = QStringList{QStringLiteral("整理")};
    createTask(t6);

    // 7. Completed task for Today (gives an encouraging initial progress ring!)
    Task t7;
    t7.title = QStringLiteral("晨间 20 分钟拉伸与户外交替快走");
    t7.listId = lifeId;
    t7.priority = Priority::Low;
    t7.dueDate = today;
    t7.completed = true;
    t7.completedAt = QDateTime::currentDateTime().addSecs(-7200);
    t7.tags = QStringList{QStringLiteral("健康")};
    createTask(t7);
}

QVector<TaskList> Database::getLists() const {
    QVector<TaskList> result;
    QSqlQuery q(m_db);
    q.exec(QStringLiteral(
        "SELECT l.id, l.name, l.color, l.sort_order, "
        "  (SELECT COUNT(*) FROM tasks t WHERE t.list_id = l.id AND t.completed = 0) AS active_cnt "
        "FROM lists l ORDER BY l.sort_order ASC, l.id ASC"));
    while (q.next()) {
        TaskList item;
        item.id = q.value(0).toInt();
        item.name = q.value(1).toString();
        item.color = q.value(2).toString();
        item.sortOrder = q.value(3).toInt();
        item.activeCount = q.value(4).toInt();
        result.append(item);
    }
    return result;
}

QMap<int, TaskList> Database::getListMap() const {
    QMap<int, TaskList> map;
    for (const auto& l : getLists()) {
        map.insert(l.id, l);
    }
    return map;
}

int Database::createList(const QString& name, const QString& color) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO lists(name, color, sort_order) VALUES(:name, :color, "
                             "(SELECT COALESCE(MAX(sort_order), 0) + 1 FROM lists))"));
    q.bindValue(QStringLiteral(":name"), name.trimmed());
    q.bindValue(QStringLiteral(":color"), color.isEmpty() ? QStringLiteral("#3B82F6") : color);
    if (!q.exec()) return 0;
    return q.lastInsertId().toInt();
}

bool Database::updateList(int listId, const QString& name, const QString& color) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE lists SET name = :name, color = :color WHERE id = :id"));
    q.bindValue(QStringLiteral(":name"), name.trimmed());
    q.bindValue(QStringLiteral(":color"), color);
    q.bindValue(QStringLiteral(":id"), listId);
    return q.exec();
}

bool Database::deleteList(int listId) {
    QSqlQuery moveQ(m_db);
    moveQ.prepare(QStringLiteral("UPDATE tasks SET list_id = 0 WHERE list_id = :id"));
    moveQ.bindValue(QStringLiteral(":id"), listId);
    moveQ.exec();

    QSqlQuery delQ(m_db);
    delQ.prepare(QStringLiteral("DELETE FROM lists WHERE id = :id"));
    delQ.bindValue(QStringLiteral(":id"), listId);
    return delQ.exec();
}

int Database::createTask(const Task& task) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO tasks(title, notes, list_id, priority, completed, starred, "
        "  due_date, reminder_time, recurrence, tags, pomodoro_count, created_at, completed_at, sort_order) "
        "VALUES(:title, :notes, :list_id, :priority, :completed, :starred, "
        "  :due_date, :reminder_time, :recurrence, :tags, :pomodoro_count, :created_at, :completed_at, "
        "  (SELECT COALESCE(MAX(sort_order), 0) + 1 FROM tasks))"));

    const QDateTime created = task.createdAt.isValid() ? task.createdAt : QDateTime::currentDateTime();
    q.bindValue(QStringLiteral(":title"), task.title.trimmed());
    q.bindValue(QStringLiteral(":notes"), task.notes);
    q.bindValue(QStringLiteral(":list_id"), task.listId);
    q.bindValue(QStringLiteral(":priority"), static_cast<int>(task.priority));
    q.bindValue(QStringLiteral(":completed"), task.completed ? 1 : 0);
    q.bindValue(QStringLiteral(":starred"), task.starred ? 1 : 0);
    q.bindValue(QStringLiteral(":due_date"), task.dueDate.isValid() ? task.dueDate.toString(Qt::ISODate) : QString());
    q.bindValue(QStringLiteral(":reminder_time"), task.reminderTime.trimmed());
    q.bindValue(QStringLiteral(":recurrence"), static_cast<int>(task.recurrence));
    q.bindValue(QStringLiteral(":tags"), joinTags(task.tags));
    q.bindValue(QStringLiteral(":pomodoro_count"), task.pomodoroCount);
    q.bindValue(QStringLiteral(":created_at"), created.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":completed_at"), task.completedAt.isValid() ? task.completedAt.toString(Qt::ISODate) : QString());

    if (!q.exec()) return 0;
    const int newId = q.lastInsertId().toInt();
    for (const auto& st : task.subtasks) {
        createSubtask(newId, st.title, st.completed);
    }
    return newId;
}

bool Database::updateTask(const Task& task) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "UPDATE tasks SET title = :title, notes = :notes, list_id = :list_id, "
        "  priority = :priority, completed = :completed, starred = :starred, "
        "  due_date = :due_date, reminder_time = :reminder_time, recurrence = :recurrence, "
        "  tags = :tags, pomodoro_count = :pomodoro_count, completed_at = :completed_at "
        "WHERE id = :id"));
    q.bindValue(QStringLiteral(":title"), task.title.trimmed());
    q.bindValue(QStringLiteral(":notes"), task.notes);
    q.bindValue(QStringLiteral(":list_id"), task.listId);
    q.bindValue(QStringLiteral(":priority"), static_cast<int>(task.priority));
    q.bindValue(QStringLiteral(":completed"), task.completed ? 1 : 0);
    q.bindValue(QStringLiteral(":starred"), task.starred ? 1 : 0);
    q.bindValue(QStringLiteral(":due_date"), task.dueDate.isValid() ? task.dueDate.toString(Qt::ISODate) : QString());
    q.bindValue(QStringLiteral(":reminder_time"), task.reminderTime.trimmed());
    q.bindValue(QStringLiteral(":recurrence"), static_cast<int>(task.recurrence));
    q.bindValue(QStringLiteral(":tags"), joinTags(task.tags));
    q.bindValue(QStringLiteral(":pomodoro_count"), task.pomodoroCount);
    q.bindValue(QStringLiteral(":completed_at"), task.completedAt.isValid() ? task.completedAt.toString(Qt::ISODate) : QString());
    q.bindValue(QStringLiteral(":id"), task.id);
    return q.exec();
}

bool Database::deleteTask(int taskId) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM tasks WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), taskId);
    return q.exec();
}

int Database::restoreTask(const Task& task) {
    return createTask(task);
}

Task Database::taskFromQuery(QSqlQuery& q, const QMap<int, TaskList>& listMap) const {
    Task t;
    t.id = q.value(0).toInt();
    t.title = q.value(1).toString();
    t.notes = q.value(2).toString();
    t.listId = q.value(3).toInt();
    t.priority = static_cast<Priority>(q.value(4).toInt());
    t.completed = q.value(5).toInt() != 0;
    t.starred = q.value(6).toInt() != 0;
    const QString dueStr = q.value(7).toString();
    if (!dueStr.isEmpty()) t.dueDate = QDate::fromString(dueStr, Qt::ISODate);
    t.reminderTime = q.value(8).toString();
    t.recurrence = static_cast<Recurrence>(q.value(9).toInt());
    t.tags = splitTags(q.value(10).toString());
    t.pomodoroCount = q.value(11).toInt();
    t.createdAt = QDateTime::fromString(q.value(12).toString(), Qt::ISODate);
    const QString compStr = q.value(13).toString();
    if (!compStr.isEmpty()) t.completedAt = QDateTime::fromString(compStr, Qt::ISODate);
    t.sortOrder = q.value(14).toInt();

    if (listMap.contains(t.listId)) {
        t.listName = listMap.value(t.listId).name;
        t.listColor = listMap.value(t.listId).color;
    } else {
        t.listName = QStringLiteral("收件箱");
        t.listColor = QStringLiteral("#64748B");
    }
    t.subtasks = getSubtasks(t.id);
    return t;
}

Task Database::getTaskById(int taskId) const {
    const auto listMap = getListMap();
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT id, title, notes, list_id, priority, completed, starred, due_date, "
        "  reminder_time, recurrence, tags, pomodoro_count, created_at, completed_at, sort_order "
        "FROM tasks WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), taskId);
    if (q.exec() && q.next()) {
        return taskFromQuery(q, listMap);
    }
    return Task();
}

bool Database::setTaskCompleted(int taskId, bool completed, int* spawnedNextTaskId) {
    if (spawnedNextTaskId) *spawnedNextTaskId = 0;

    Task existing = getTaskById(taskId);
    if (existing.id == 0) return false;

    const bool wasCompleted = existing.completed;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET completed = :c, completed_at = :ca WHERE id = :id"));
    q.bindValue(QStringLiteral(":c"), completed ? 1 : 0);
    q.bindValue(QStringLiteral(":ca"), completed ? QDateTime::currentDateTime().toString(Qt::ISODate) : QString());
    q.bindValue(QStringLiteral(":id"), taskId);
    if (!q.exec()) return false;

    // Auto-schedule next occurrence when completing a recurring task
    if (completed && !wasCompleted && existing.recurrence != Recurrence::None) {
        Task next = existing;
        next.id = 0;
        next.completed = false;
        next.completedAt = QDateTime();
        next.createdAt = QDateTime::currentDateTime();
        next.dueDate = existing.nextRecurrenceDate();
        next.pomodoroCount = 0;
        for (auto& st : next.subtasks) {
            st.id = 0;
            st.completed = false;
        }
        const int nextId = createTask(next);
        if (spawnedNextTaskId) *spawnedNextTaskId = nextId;
    }

    return true;
}

bool Database::setTaskStarred(int taskId, bool starred) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET starred = :s WHERE id = :id"));
    q.bindValue(QStringLiteral(":s"), starred ? 1 : 0);
    q.bindValue(QStringLiteral(":id"), taskId);
    return q.exec();
}

bool Database::incrementPomodoro(int taskId) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET pomodoro_count = pomodoro_count + 1 WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), taskId);
    return q.exec();
}

int Database::clearCompletedTasks() {
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("DELETE FROM tasks WHERE completed = 1"))) {
        return 0;
    }
    return q.numRowsAffected();
}

QVector<Task> Database::queryTasks(SmartView view,
                                   int listId,
                                   const QString& searchText,
                                   const QString& tagFilter,
                                   bool includeCompleted,
                                   SortOrder sortOrder) const {
    const auto listMap = getListMap();
    const QString todayIso = QDate::currentDate().toString(Qt::ISODate);
    const QString next7Iso = QDate::currentDate().addDays(7).toString(Qt::ISODate);

    QStringList whereClauses;
    QVariantMap binds;

    if (view == SmartView::Completed) {
        whereClauses << QStringLiteral("completed = 1");
    } else if (!includeCompleted) {
        whereClauses << QStringLiteral("completed = 0");
    }

    switch (view) {
        case SmartView::Today:
            if (includeCompleted) {
                whereClauses << QStringLiteral(
                    "((completed = 0 AND due_date != '' AND due_date <= :today) "
                    "OR (completed = 1 AND (due_date = :today OR substr(completed_at, 1, 10) = :today)))");
            } else {
                whereClauses << QStringLiteral("(due_date != '' AND due_date <= :today)");
            }
            binds.insert(QStringLiteral(":today"), todayIso);
            break;
        case SmartView::Inbox:
            whereClauses << QStringLiteral("list_id = 0");
            break;
        case SmartView::Upcoming:
            whereClauses << QStringLiteral("(due_date != '' AND due_date >= :today AND due_date <= :next7)");
            binds.insert(QStringLiteral(":today"), todayIso);
            binds.insert(QStringLiteral(":next7"), next7Iso);
            break;
        case SmartView::Starred:
            whereClauses << QStringLiteral("starred = 1");
            break;
        case SmartView::CustomList:
            whereClauses << QStringLiteral("list_id = :list_id");
            binds.insert(QStringLiteral(":list_id"), listId);
            break;
        case SmartView::All:
        case SmartView::Completed:
        case SmartView::Calendar:
        case SmartView::Focus:
        default:
            break;
    }

    const QString trimmedSearch = searchText.trimmed();
    if (!trimmedSearch.isEmpty()) {
        whereClauses << QStringLiteral("(title LIKE :search OR notes LIKE :search OR tags LIKE :search)");
        binds.insert(QStringLiteral(":search"), QStringLiteral("%") + trimmedSearch + QStringLiteral("%"));
    }

    QString sql = QStringLiteral(
        "SELECT id, title, notes, list_id, priority, completed, starred, due_date, "
        "  reminder_time, recurrence, tags, pomodoro_count, created_at, completed_at, sort_order "
        "FROM tasks");
    if (!whereClauses.isEmpty()) {
        sql += QStringLiteral(" WHERE ") + whereClauses.join(QStringLiteral(" AND "));
    }

    if (view == SmartView::Completed) {
        sql += QStringLiteral(" ORDER BY completed_at DESC, id DESC");
    } else {
        switch (sortOrder) {
            case SortOrder::PriorityDesc:
                sql += QStringLiteral(" ORDER BY completed ASC, priority DESC, starred DESC, "
                                      "CASE WHEN due_date = '' THEN '9999-99-99' ELSE due_date END ASC, id DESC");
                break;
            case SortOrder::DueDateAsc:
                sql += QStringLiteral(" ORDER BY completed ASC, "
                                      "CASE WHEN due_date = '' THEN '9999-99-99' ELSE due_date END ASC, priority DESC, id DESC");
                break;
            case SortOrder::CreatedDesc:
                sql += QStringLiteral(" ORDER BY completed ASC, created_at DESC, id DESC");
                break;
            case SortOrder::Default:
            default:
                sql += QStringLiteral(" ORDER BY completed ASC, starred DESC, priority DESC, "
                                      "CASE WHEN due_date = '' THEN '9999-99-99' ELSE due_date END ASC, sort_order ASC, id DESC");
                break;
        }
    }

    QSqlQuery q(m_db);
    q.prepare(sql);
    for (auto it = binds.constBegin(); it != binds.constEnd(); ++it) {
        q.bindValue(it.key(), it.value());
    }

    QVector<Task> result;
    const QString trimmedTag = tagFilter.trimmed();
    if (q.exec()) {
        while (q.next()) {
            Task t = taskFromQuery(q, listMap);
            if (!trimmedTag.isEmpty() && !t.tags.contains(trimmedTag)) {
                continue;
            }
            result.append(t);
        }
    }
    return result;
}

QVector<Task> Database::getTasksForDate(const QDate& date, bool includeCompleted) const {
    const auto listMap = getListMap();
    QSqlQuery q(m_db);
    QString sql = QStringLiteral(
        "SELECT id, title, notes, list_id, priority, completed, starred, due_date, "
        "  reminder_time, recurrence, tags, pomodoro_count, created_at, completed_at, sort_order "
        "FROM tasks WHERE due_date = :d ");
    if (!includeCompleted) {
        sql += QStringLiteral("AND completed = 0 ");
    }
    sql += QStringLiteral("ORDER BY completed ASC, priority DESC, starred DESC, id ASC");
    q.prepare(sql);
    q.bindValue(QStringLiteral(":d"), date.toString(Qt::ISODate));

    QVector<Task> out;
    if (q.exec()) {
        while (q.next()) {
            out.append(taskFromQuery(q, listMap));
        }
    }
    return out;
}

QMap<QDate, QVector<QColor>> Database::getMonthTaskIndicators(int year, int month) const {
    QMap<QDate, QVector<QColor>> result;
    const QDate first(year, month, 1);
    const QDate last(year, month, first.daysInMonth());

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT due_date, priority, completed FROM tasks "
        "WHERE due_date >= :start AND due_date <= :end "
        "ORDER BY completed ASC, priority DESC"));
    q.bindValue(QStringLiteral(":start"), first.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":end"), last.toString(Qt::ISODate));

    if (q.exec()) {
        while (q.next()) {
            const QDate d = QDate::fromString(q.value(0).toString(), Qt::ISODate);
            if (!d.isValid()) continue;
            const Priority p = static_cast<Priority>(q.value(1).toInt());
            const bool comp = q.value(2).toInt() != 0;

            QColor dotColor;
            if (comp) {
                dotColor = QColor(QStringLiteral("#10B981"));
            } else if (p == Priority::High) {
                dotColor = QColor(QStringLiteral("#EF4444"));
            } else if (p == Priority::Medium) {
                dotColor = QColor(QStringLiteral("#F59E0B"));
            } else {
                dotColor = QColor(QStringLiteral("#3B82F6"));
            }

            auto& vec = result[d];
            if (vec.size() < 4) {
                vec.append(dotColor);
            }
        }
    }
    return result;
}

QVector<Task> Database::getDueReminders(const QDate& date, const QString& hhmm) const {
    const auto listMap = getListMap();
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT id, title, notes, list_id, priority, completed, starred, due_date, "
        "  reminder_time, recurrence, tags, pomodoro_count, created_at, completed_at, sort_order "
        "FROM tasks WHERE completed = 0 AND due_date = :d AND reminder_time = :t"));
    q.bindValue(QStringLiteral(":d"), date.toString(Qt::ISODate));
    q.bindValue(QStringLiteral(":t"), hhmm);

    QVector<Task> out;
    if (q.exec()) {
        while (q.next()) {
            out.append(taskFromQuery(q, listMap));
        }
    }
    return out;
}

ViewCounts Database::getViewCounts() const {
    ViewCounts c;
    const QString todayIso = QDate::currentDate().toString(Qt::ISODate);
    const QString next7Iso = QDate::currentDate().addDays(7).toString(Qt::ISODate);

    auto runScalar = [&](const QString& sql, const QVariantMap& binds = {}) -> int {
        QSqlQuery q(m_db);
        q.prepare(sql);
        for (auto it = binds.constBegin(); it != binds.constEnd(); ++it) {
            q.bindValue(it.key(), it.value());
        }
        return (q.exec() && q.next()) ? q.value(0).toInt() : 0;
    };

    c.today = runScalar(
        QStringLiteral("SELECT COUNT(*) FROM tasks WHERE completed = 0 AND due_date != '' AND due_date <= :t"),
        {{QStringLiteral(":t"), todayIso}});
    c.todayCompleted = runScalar(
        QStringLiteral("SELECT COUNT(*) FROM tasks WHERE completed = 1 AND (due_date = :t OR substr(completed_at, 1, 10) = :t)"),
        {{QStringLiteral(":t"), todayIso}});
    c.inbox = runScalar(QStringLiteral("SELECT COUNT(*) FROM tasks WHERE completed = 0 AND list_id = 0"));
    c.upcoming = runScalar(
        QStringLiteral("SELECT COUNT(*) FROM tasks WHERE completed = 0 AND due_date >= :t AND due_date <= :n"),
        {{QStringLiteral(":t"), todayIso}, {QStringLiteral(":n"), next7Iso}});
    c.starred = runScalar(QStringLiteral("SELECT COUNT(*) FROM tasks WHERE completed = 0 AND starred = 1"));
    c.allActive = runScalar(QStringLiteral("SELECT COUNT(*) FROM tasks WHERE completed = 0"));
    c.completed = runScalar(QStringLiteral("SELECT COUNT(*) FROM tasks WHERE completed = 1"));

    return c;
}

QStringList Database::getAllTags() const {
    QSet<QString> tagSet;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT tags FROM tasks WHERE tags != ''"))) {
        while (q.next()) {
            for (const QString& t : splitTags(q.value(0).toString())) {
                tagSet.insert(t);
            }
        }
    }
    QStringList list(tagSet.begin(), tagSet.end());
    std::sort(list.begin(), list.end());
    return list;
}

QVector<Subtask> Database::getSubtasks(int taskId) const {
    QVector<Subtask> out;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT id, task_id, title, completed, sort_order FROM subtasks "
        "WHERE task_id = :tid ORDER BY sort_order ASC, id ASC"));
    q.bindValue(QStringLiteral(":tid"), taskId);
    if (q.exec()) {
        while (q.next()) {
            Subtask s;
            s.id = q.value(0).toInt();
            s.taskId = q.value(1).toInt();
            s.title = q.value(2).toString();
            s.completed = q.value(3).toInt() != 0;
            s.sortOrder = q.value(4).toInt();
            out.append(s);
        }
    }
    return out;
}

int Database::createSubtask(int taskId, const QString& title, bool completed) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO subtasks(task_id, title, completed, sort_order) "
        "VALUES(:tid, :title, :comp, (SELECT COALESCE(MAX(sort_order), 0) + 1 FROM subtasks WHERE task_id = :tid2))"));
    q.bindValue(QStringLiteral(":tid"), taskId);
    q.bindValue(QStringLiteral(":title"), title.trimmed());
    q.bindValue(QStringLiteral(":comp"), completed ? 1 : 0);
    q.bindValue(QStringLiteral(":tid2"), taskId);
    if (!q.exec()) return 0;
    return q.lastInsertId().toInt();
}

bool Database::updateSubtask(int subtaskId, const QString& title, bool completed) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE subtasks SET title = :title, completed = :comp WHERE id = :id"));
    q.bindValue(QStringLiteral(":title"), title.trimmed());
    q.bindValue(QStringLiteral(":comp"), completed ? 1 : 0);
    q.bindValue(QStringLiteral(":id"), subtaskId);
    return q.exec();
}

bool Database::deleteSubtask(int subtaskId) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM subtasks WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), subtaskId);
    return q.exec();
}

QString Database::getSetting(const QString& key, const QString& defaultValue) const {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT value FROM settings WHERE key = :k"));
    q.bindValue(QStringLiteral(":k"), key);
    if (q.exec() && q.next()) {
        return q.value(0).toString();
    }
    return defaultValue;
}

void Database::setSetting(const QString& key, const QString& value) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT OR REPLACE INTO settings(key, value) VALUES(:k, :v)"));
    q.bindValue(QStringLiteral(":k"), key);
    q.bindValue(QStringLiteral(":v"), value);
    q.exec();
}

QByteArray Database::exportToJson() const {
    QJsonObject root;
    root.insert(QStringLiteral("app"), QStringLiteral("LuminaTodo"));
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("exported_at"), QDateTime::currentDateTime().toString(Qt::ISODate));

    QJsonArray listsArr;
    for (const auto& l : getLists()) {
        QJsonObject obj;
        obj.insert(QStringLiteral("id"), l.id);
        obj.insert(QStringLiteral("name"), l.name);
        obj.insert(QStringLiteral("color"), l.color);
        listsArr.append(obj);
    }
    root.insert(QStringLiteral("lists"), listsArr);

    QJsonArray tasksArr;
    const auto all = queryTasks(SmartView::All, 0, QString(), QString(), true, SortOrder::CreatedDesc);
    for (const auto& t : all) {
        QJsonObject obj;
        obj.insert(QStringLiteral("title"), t.title);
        obj.insert(QStringLiteral("notes"), t.notes);
        obj.insert(QStringLiteral("list_id"), t.listId);
        obj.insert(QStringLiteral("list_name"), t.listName);
        obj.insert(QStringLiteral("priority"), static_cast<int>(t.priority));
        obj.insert(QStringLiteral("completed"), t.completed);
        obj.insert(QStringLiteral("starred"), t.starred);
        obj.insert(QStringLiteral("due_date"), t.dueDate.isValid() ? t.dueDate.toString(Qt::ISODate) : QString());
        obj.insert(QStringLiteral("reminder_time"), t.reminderTime);
        obj.insert(QStringLiteral("recurrence"), static_cast<int>(t.recurrence));
        obj.insert(QStringLiteral("tags"), QJsonArray::fromStringList(t.tags));
        obj.insert(QStringLiteral("pomodoro_count"), t.pomodoroCount);
        obj.insert(QStringLiteral("created_at"), t.createdAt.toString(Qt::ISODate));
        obj.insert(QStringLiteral("completed_at"), t.completedAt.isValid() ? t.completedAt.toString(Qt::ISODate) : QString());

        QJsonArray subsArr;
        for (const auto& st : t.subtasks) {
            QJsonObject so;
            so.insert(QStringLiteral("title"), st.title);
            so.insert(QStringLiteral("completed"), st.completed);
            subsArr.append(so);
        }
        obj.insert(QStringLiteral("subtasks"), subsArr);
        tasksArr.append(obj);
    }
    root.insert(QStringLiteral("tasks"), tasksArr);

    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool Database::importFromJson(const QByteArray& jsonData, int* importedTasksCount, QString* errorMsg) {
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonData, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorMsg) *errorMsg = QStringLiteral("JSON 文件格式无效：") + err.errorString();
        return false;
    }

    const QJsonObject root = doc.object();
    const QJsonArray listsArr = root.value(QStringLiteral("lists")).toArray();
    const QJsonArray tasksArr = root.value(QStringLiteral("tasks")).toArray();

    // Map imported list IDs -> existing/new list IDs by name
    QMap<QString, int> nameToListId;
    for (const auto& l : getLists()) {
        nameToListId.insert(l.name, l.id);
    }
    QMap<int, int> oldIdToNewId;
    for (const QJsonValue& v : listsArr) {
        const QJsonObject lo = v.toObject();
        const int oldId = lo.value(QStringLiteral("id")).toInt();
        const QString name = lo.value(QStringLiteral("name")).toString().trimmed();
        const QString color = lo.value(QStringLiteral("color")).toString(QStringLiteral("#3B82F6"));
        if (name.isEmpty()) continue;
        if (nameToListId.contains(name)) {
            oldIdToNewId.insert(oldId, nameToListId.value(name));
        } else {
            const int newId = createList(name, color);
            nameToListId.insert(name, newId);
            oldIdToNewId.insert(oldId, newId);
        }
    }

    int count = 0;
    for (const QJsonValue& v : tasksArr) {
        const QJsonObject to = v.toObject();
        Task t;
        t.title = to.value(QStringLiteral("title")).toString().trimmed();
        if (t.title.isEmpty()) continue;
        t.notes = to.value(QStringLiteral("notes")).toString();
        const int oldListId = to.value(QStringLiteral("list_id")).toInt();
        t.listId = oldIdToNewId.value(oldListId, 0);
        t.priority = static_cast<Priority>(to.value(QStringLiteral("priority")).toInt());
        t.completed = to.value(QStringLiteral("completed")).toBool();
        t.starred = to.value(QStringLiteral("starred")).toBool();
        const QString ds = to.value(QStringLiteral("due_date")).toString();
        if (!ds.isEmpty()) t.dueDate = QDate::fromString(ds, Qt::ISODate);
        t.reminderTime = to.value(QStringLiteral("reminder_time")).toString();
        t.recurrence = static_cast<Recurrence>(to.value(QStringLiteral("recurrence")).toInt());
        for (const QJsonValue& tv : to.value(QStringLiteral("tags")).toArray()) {
            t.tags.append(tv.toString());
        }
        t.pomodoroCount = to.value(QStringLiteral("pomodoro_count")).toInt();
        t.createdAt = QDateTime::fromString(to.value(QStringLiteral("created_at")).toString(), Qt::ISODate);
        if (!t.createdAt.isValid()) t.createdAt = QDateTime::currentDateTime();
        const QString cs = to.value(QStringLiteral("completed_at")).toString();
        if (!cs.isEmpty()) t.completedAt = QDateTime::fromString(cs, Qt::ISODate);

        for (const QJsonValue& sv : to.value(QStringLiteral("subtasks")).toArray()) {
            const QJsonObject so = sv.toObject();
            Subtask st;
            st.title = so.value(QStringLiteral("title")).toString().trimmed();
            st.completed = so.value(QStringLiteral("completed")).toBool();
            if (!st.title.isEmpty()) t.subtasks.append(st);
        }

        if (createTask(t) > 0) {
            ++count;
        }
    }

    if (importedTasksCount) *importedTasksCount = count;
    return true;
}

QString Database::exportToMarkdown() const {
    QString md;
    md += QStringLiteral("# 拾光待办 (Lumina Todo) 导出清单\n\n");
    md += QStringLiteral("> 导出时间：%1\n\n").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm")));

    const auto all = queryTasks(SmartView::All, 0, QString(), QString(), true, SortOrder::Default);
    QMap<QString, QVector<Task>> grouped;
    for (const auto& t : all) {
        grouped[t.listName].append(t);
    }

    for (auto it = grouped.constBegin(); it != grouped.constEnd(); ++it) {
        md += QStringLiteral("## %1\n\n").arg(it.key());
        for (const auto& t : it.value()) {
            md += QStringLiteral("- [%1] %2").arg(t.completed ? QStringLiteral("x") : QStringLiteral(" "), t.title);
            QStringList meta;
            if (t.priority != Priority::None) meta << priorityLabel(t.priority);
            if (t.dueDate.isValid()) meta << t.dueDate.toString(Qt::ISODate);
            if (!t.tags.isEmpty()) meta << QStringLiteral("#") + t.tags.join(QStringLiteral(" #"));
            if (!meta.isEmpty()) {
                md += QStringLiteral("  *(%1)*").arg(meta.join(QStringLiteral(" · ")));
            }
            md += QStringLiteral("\n");
            if (!t.notes.trimmed().isEmpty()) {
                md += QStringLiteral("  > %1\n").arg(t.notes.trimmed().replace(QStringLiteral("\n"), QStringLiteral("\n  > ")));
            }
            for (const auto& st : t.subtasks) {
                md += QStringLiteral("  - [%1] %2\n").arg(st.completed ? QStringLiteral("x") : QStringLiteral(" "), st.title);
            }
        }
        md += QStringLiteral("\n");
    }
    return md;
}

} // namespace lumina
