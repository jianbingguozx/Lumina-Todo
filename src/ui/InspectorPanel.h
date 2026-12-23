#pragma once

#include "Theme.h"
#include "core/Models.h"

#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

namespace lumina {

class InspectorPanel : public QWidget {
    Q_OBJECT
public:
    explicit InspectorPanel(QWidget* parent = nullptr);

    void applyTheme(const ThemePalette& palette);
    void setLists(const QVector<TaskList>& lists);
    void setTask(const Task& task);
    void clearTask();
    int currentTaskId() const { return m_task.id; }

signals:
    void closeRequested();
    void taskUpdated(const Task& task);
    void toggleCompletedRequested(int taskId, bool completed);
    void deleteTaskRequested(int taskId);
    void focusTaskRequested(int taskId);
    void subtaskAdded(int taskId, const QString& title);
    void subtaskToggled(int subtaskId, const QString& title, bool completed);
    void subtaskDeleted(int subtaskId);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void commitChanges();
    void rebuildSubtasks();
    void rebuildTags();
    void updatePriorityButtons();
    void updateDueDateDisplay();
    void updateStatusButtons();
    void showCalendarPicker();

    ThemePalette m_palette;
    QVector<TaskList> m_lists;
    Task m_task;
    bool m_loading = false;

    QLabel* m_headerTitle = nullptr;
    QPushButton* m_focusBtn = nullptr;
    QPushButton* m_closeBtn = nullptr;

    QWidget* m_emptyState = nullptr;
    QLabel* m_emptyLabel = nullptr;
    QWidget* m_editorScroll = nullptr;

    QPushButton* m_completeBtn = nullptr;
    QLineEdit* m_titleEdit = nullptr;
    QPushButton* m_starBtn = nullptr;

    QLabel* m_notesLabel = nullptr;
    QPlainTextEdit* m_notesEdit = nullptr;

    QLabel* m_subtaskLabel = nullptr;
    QWidget* m_subtaskListWidget = nullptr;
    QVBoxLayout* m_subtaskLayout = nullptr;
    QLineEdit* m_newSubtaskEdit = nullptr;

    QLabel* m_scheduleLabel = nullptr;
    QLabel* m_dueValueLabel = nullptr;
    QPushButton* m_dueTodayBtn = nullptr;
    QPushButton* m_dueTomBtn = nullptr;
    QPushButton* m_dueNextWeekBtn = nullptr;
    QPushButton* m_duePickBtn = nullptr;
    QPushButton* m_dueClearBtn = nullptr;

    QLineEdit* m_reminderEdit = nullptr;
    QPushButton* m_reminderClearBtn = nullptr;
    QComboBox* m_recurrenceCombo = nullptr;

    QPushButton* m_prioNoneBtn = nullptr;
    QPushButton* m_prioLowBtn = nullptr;
    QPushButton* m_prioMedBtn = nullptr;
    QPushButton* m_prioHighBtn = nullptr;

    QComboBox* m_listCombo = nullptr;

    QWidget* m_tagsContainer = nullptr;
    QGridLayout* m_tagsGridLayout = nullptr;
    QLineEdit* m_newTagEdit = nullptr;

    QLabel* m_createdLabel = nullptr;
    QPushButton* m_deleteBtn = nullptr;
};

} // namespace lumina
