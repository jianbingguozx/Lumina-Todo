#include "core/Database.h"

#include <QtTest/QtTest>

using namespace lumina;

class DatabaseTest : public QObject {
    Q_OBJECT
private slots:
    void testCrudAndSubtasks() {
        Database db(QStringLiteral("test_crud"));
        QVERIFY(db.init(QStringLiteral(":memory:"), false));

        const int listId = db.createList(QStringLiteral("工作"), QStringLiteral("#4F46E5"));
        QVERIFY(listId > 0);
        QCOMPARE(db.getLists().size(), 1);

        Task t;
        t.title = QStringLiteral("写架构文档");
        t.notes = QStringLiteral("包含模块划分");
        t.listId = listId;
        t.priority = Priority::High;
        t.starred = true;
        t.dueDate = QDate::currentDate();
        t.reminderTime = QStringLiteral("15:00");
        t.tags = QStringList{QStringLiteral("架构"), QStringLiteral("重要")};

        const int tid = db.createTask(t);
        QVERIFY(tid > 0);

        const int st1 = db.createSubtask(tid, QStringLiteral("画出数据流图"), false);
        const int st2 = db.createSubtask(tid, QStringLiteral("核对接口"), true);
        QVERIFY(st1 > 0 && st2 > 0);

        Task fetched = db.getTaskById(tid);
        QCOMPARE(fetched.title, QStringLiteral("写架构文档"));
        QCOMPARE(fetched.priority, Priority::High);
        QCOMPARE(fetched.subtasks.size(), 2);
        QCOMPARE(fetched.completedSubtaskCount(), 1);
        QCOMPARE(fetched.tags.size(), 2);

        // Search
        const auto found = db.queryTasks(SmartView::All, 0, QStringLiteral("模块划分"), QString(), false, SortOrder::Default);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().id, tid);

        // Tag filter
        const auto byTag = db.queryTasks(SmartView::All, 0, QString(), QStringLiteral("架构"), false, SortOrder::Default);
        QCOMPARE(byTag.size(), 1);

        // Delete & Restore (Undo)
        QVERIFY(db.deleteTask(tid));
        QCOMPARE(db.getTaskById(tid).id, 0);
        const int restoredId = db.restoreTask(fetched);
        QVERIFY(restoredId > 0);
        QCOMPARE(db.getTaskById(restoredId).subtasks.size(), 2);
    }

    void testRecurrenceAutoSpawn() {
        Database db(QStringLiteral("test_recur"));
        QVERIFY(db.init(QStringLiteral(":memory:"), false));

        Task t;
        t.title = QStringLiteral("每日晨跑");
        t.dueDate = QDate::currentDate();
        t.recurrence = Recurrence::Daily;
        const int tid = db.createTask(t);
        db.createSubtask(tid, QStringLiteral("热身拉伸"), true);

        int spawnedId = 0;
        QVERIFY(db.setTaskCompleted(tid, true, &spawnedId));
        QVERIFY(spawnedId > 0);

        const Task orig = db.getTaskById(tid);
        const Task next = db.getTaskById(spawnedId);
        QVERIFY(orig.completed);
        QVERIFY(!next.completed);
        QCOMPARE(next.dueDate, QDate::currentDate().addDays(1));
        QCOMPARE(next.subtasks.size(), 1);
        QVERIFY(!next.subtasks.first().completed);
    }

    void testExportImportJsonAndMarkdown() {
        Database db1(QStringLiteral("test_exp1"));
        QVERIFY(db1.init(QStringLiteral(":memory:"), true));
        const QByteArray json = db1.exportToJson();
        QVERIFY(json.contains("LuminaTodo"));

        const QString md = db1.exportToMarkdown();
        QVERIFY(md.contains("# 拾光待办"));

        Database db2(QStringLiteral("test_exp2"));
        QVERIFY(db2.init(QStringLiteral(":memory:"), false));
        int count = 0;
        QString err;
        QVERIFY2(db2.importFromJson(json, &count, &err), qPrintable(err));
        QVERIFY(count >= 6);
        QCOMPARE(db2.getLists().size(), db1.getLists().size());
    }
};

QTEST_GUILESS_MAIN(DatabaseTest)
#include "test_database.moc"
