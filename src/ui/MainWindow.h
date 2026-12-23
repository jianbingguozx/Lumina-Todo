#pragma once

#include "CalendarView.h"
#include "FocusWidget.h"
#include "InspectorPanel.h"
#include "ProgressRing.h"
#include "QuickAddBar.h"
#include "SidebarWidget.h"
#include "Theme.h"
#include "ToastBanner.h"
#include "core/Database.h"

#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QSet>
#include <QStackedWidget>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QVBoxLayout>

namespace lumina {

class EmptyStateWidget : public QWidget {
    Q_OBJECT
public:
    explicit EmptyStateWidget(QWidget* parent = nullptr);
    void setContent(const QString& title, const QString& subtitle);
    void applyTheme(const ThemePalette& palette);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_title;
    QString m_subtitle;
    ThemePalette m_palette;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(Database* db, QWidget* parent = nullptr);
    ~MainWindow() override;

    void setThemeMode(ThemeMode mode, bool persist = true);
    void switchView(SmartView view, int listId = 0);
    void selectTask(int taskId, bool openInspector = true);
    void setInspectorOpen(bool open);
    void bindFocusTaskById(int taskId);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void setupUi();
    void setupShortcuts();
    void setupSystemTray();
    void applyTheme();

    void refreshAll();
    void refreshTaskList();
    void refreshCalendar();
    void updateViewHeader();
    void updateTagFilterMenu();

    void onTaskSubmitted(const Task& draft);
    void onTaskUpdated(const Task& task);
    void onToggleTaskCompleted(int taskId, bool completed);
    void onToggleTaskStarred(int taskId, bool starred);
    void onDeleteTask(int taskId);
    void onUndoDelete();
    void onTaskContextMenu(int taskId, const QPoint& globalPos);

    void onAddList();
    void onEditList(int listId);
    void onDeleteList(int listId);

    void onExportJson();
    void onExportMarkdown();
    void onImportJson();
    void onClearCompleted();
    void onCheckReminders();

    void showSortMenu();
    void showTagMenu();
    void sendDesktopNotification(const QString& title, const QString& body);

    Database* m_db = nullptr;
    ThemeMode m_themeMode = ThemeMode::Light;
    ThemePalette m_palette;

    SmartView m_currentView = SmartView::Today;
    int m_currentListId = 0;
    int m_selectedTaskId = 0;
    QString m_searchText;
    QString m_tagFilter;
    bool m_showCompleted = true;
    SortOrder m_sortOrder = SortOrder::Default;
    bool m_inspectorVisible = true;

    Task m_lastDeletedTask;
    bool m_hasUndoTask = false;
    QSet<QString> m_notifiedKeys;

    // Main panes
    SidebarWidget* m_sidebar = nullptr;
    QStackedWidget* m_centerStack = nullptr;
    InspectorPanel* m_inspector = nullptr;
    ToastBanner* m_toast = nullptr;

    // Tasks Page widgets
    QWidget* m_tasksPage = nullptr;
    QLabel* m_viewTitleLabel = nullptr;
    QLabel* m_viewSubLabel = nullptr;
    ProgressRing* m_todayRing = nullptr;
    QPushButton* m_tagFilterBtn = nullptr;
    QPushButton* m_showCompBtn = nullptr;
    QPushButton* m_sortBtn = nullptr;
    QPushButton* m_clearCompBtn = nullptr;
    QPushButton* m_inspectorToggleBtn = nullptr;

    QuickAddBar* m_quickAddBar = nullptr;
    QWidget* m_taskListContent = nullptr;
    QVBoxLayout* m_taskListLayout = nullptr;
    EmptyStateWidget* m_emptyState = nullptr;

    // Other Center Views
    CalendarView* m_calendarView = nullptr;
    FocusWidget* m_focusWidget = nullptr;

    // Background & tray
    QTimer* m_reminderTimer = nullptr;
    QSystemTrayIcon* m_trayIcon = nullptr;
};

} // namespace lumina
