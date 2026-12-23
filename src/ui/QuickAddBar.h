#pragma once

#include "Theme.h"
#include "core/Models.h"

#include <QDate>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QWidget>

namespace lumina {

class QuickAddBar : public QWidget {
    Q_OBJECT
public:
    explicit QuickAddBar(QWidget* parent = nullptr);

    void applyTheme(const ThemePalette& palette);
    void setAvailableLists(const QVector<TaskList>& lists);
    void setDefaultContext(const QDate& defaultDue, int defaultListId, bool defaultStarred = false);
    void focusInput();

signals:
    void taskSubmitted(const Task& draft);

protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void submit();
    void updateChipLabels();
    void showDateMenu();
    void showPriorityMenu();
    void showListMenu();

    ThemePalette m_palette;
    QVector<TaskList> m_lists;
    bool m_focused = false;

    QDate m_dueDate;
    Priority m_priority = Priority::None;
    int m_listId = 0;
    bool m_starred = false;

    QLabel* m_plusIcon = nullptr;
    QLineEdit* m_titleInput = nullptr;
    QPushButton* m_submitBtn = nullptr;

    QPushButton* m_dateBtn = nullptr;
    QPushButton* m_priorityBtn = nullptr;
    QPushButton* m_listBtn = nullptr;
    QPushButton* m_starBtn = nullptr;
};

} // namespace lumina
