#pragma once

#include "Theme.h"
#include "VectorIcons.h"
#include "core/Models.h"

#include <QEnterEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

namespace lumina {

class SidebarNavItem : public QWidget {
    Q_OBJECT
public:
    explicit SidebarNavItem(const QString& title, QWidget* parent = nullptr);

    void setIconMode(IconKind kind, const QColor& iconColor);
    void setColorDotMode(const QColor& dotColor);
    void setTitle(const QString& title);
    void setCount(int count);
    void setSelected(bool selected);
    void applyTheme(const ThemePalette& palette);

signals:
    void clicked();
    void contextMenuRequested(const QPoint& globalPos);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent* event) override;
#else
    void enterEvent(QEvent* event) override;
#endif
    void leaveEvent(QEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    QString m_title;
    bool m_useDot = false;
    IconKind m_iconKind = IconKind::Inbox;
    QColor m_iconColor = QColor("#3B82F6");
    QColor m_dotColor = QColor("#3B82F6");
    int m_count = 0;
    bool m_selected = false;
    bool m_hovered = false;
    ThemePalette m_palette;
};

class SidebarWidget : public QWidget {
    Q_OBJECT
public:
    explicit SidebarWidget(QWidget* parent = nullptr);

    void applyTheme(const ThemePalette& palette);
    void updateCounts(const ViewCounts& counts);
    void setLists(const QVector<TaskList>& lists);
    void setActiveSelection(SmartView view, int listId = 0);
    void focusSearch();
    void clearSearch();
    void setFocusBanner(bool running, const QString& timeText, const QString& taskTitle);

signals:
    void viewSelected(SmartView view, int listId);
    void searchChanged(const QString& text);
    void addListRequested();
    void editListRequested(int listId);
    void deleteListRequested(int listId);
    void toggleThemeRequested();
    void exportJsonRequested();
    void exportMarkdownRequested();
    void importJsonRequested();
    void focusBannerClicked();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void rebuildSelectionStyles();
    void showBackupMenu();

    ThemePalette m_palette;
    SmartView m_activeView = SmartView::Today;
    int m_activeListId = 0;

    QLabel* m_brandLogo = nullptr;
    QLabel* m_brandTitle = nullptr;
    QLabel* m_brandSub = nullptr;
    QLineEdit* m_searchInput = nullptr;
    QLabel* m_searchIconLabel = nullptr;

    SidebarNavItem* m_navToday = nullptr;
    SidebarNavItem* m_navInbox = nullptr;
    SidebarNavItem* m_navUpcoming = nullptr;
    SidebarNavItem* m_navStarred = nullptr;
    SidebarNavItem* m_navAll = nullptr;
    SidebarNavItem* m_navCalendar = nullptr;
    SidebarNavItem* m_navFocus = nullptr;
    SidebarNavItem* m_navCompleted = nullptr;

    QLabel* m_listsHeader = nullptr;
    QPushButton* m_addListBtn = nullptr;
    QWidget* m_listsContainer = nullptr;
    QVBoxLayout* m_listsLayout = nullptr;
    QVector<QPair<int, SidebarNavItem*>> m_listItems;

    QPushButton* m_focusMiniPill = nullptr;
    QPushButton* m_themeBtn = nullptr;
    QPushButton* m_backupBtn = nullptr;
};

} // namespace lumina
