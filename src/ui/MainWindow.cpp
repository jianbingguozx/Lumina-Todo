#include "MainWindow.h"
#include "TaskItemWidget.h"
#include "VectorIcons.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDate>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#ifdef Q_OS_LINUX
#include <QProcess>
#endif
#include <QResizeEvent>
#include <QScrollArea>
#include <QShortcut>
#include <QStandardPaths>

namespace lumina {

// -------------------- EmptyStateWidget --------------------

EmptyStateWidget::EmptyStateWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(260);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void EmptyStateWidget::setContent(const QString& title, const QString& subtitle) {
    m_title = title;
    m_subtitle = subtitle;
    update();
}

void EmptyStateWidget::applyTheme(const ThemePalette& palette) {
    m_palette = palette;
    update();
}

void EmptyStateWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal cx = width() * 0.5;
    const qreal cy = height() * 0.42;

    // Soft halo circle
    p.setPen(Qt::NoPen);
    p.setBrush(m_palette.accentSoft);
    p.drawEllipse(QPointF(cx, cy), 42.0, 42.0);

    QColor innerRing = m_palette.accent;
    innerRing.setAlpha(45);
    p.setBrush(innerRing);
    p.drawEllipse(QPointF(cx, cy), 28.0, 28.0);

    VectorIcons::paint(p, IconKind::Completed, QRectF(cx - 16, cy - 16, 32, 32), m_palette.accent, 2.0);

    QFont tf = font();
    tf.setPixelSize(16);
    tf.setWeight(QFont::DemiBold);
    p.setFont(tf);
    p.setPen(m_palette.textPrimary);
    p.drawText(QRectF(24, cy + 54, width() - 48, 26), Qt::AlignCenter, m_title);

    QFont sf = font();
    sf.setPixelSize(13);
    p.setFont(sf);
    p.setPen(m_palette.textMuted);
    p.drawText(QRectF(24, cy + 82, width() - 48, 24), Qt::AlignCenter, m_subtitle);
}

// -------------------- ListEditDialog --------------------

namespace {

class ListEditDialog : public QDialog {
public:
    ListEditDialog(const ThemePalette& palette,
                   const QString& title,
                   const QString& initialName,
                   const QString& initialColor,
                   QWidget* parent = nullptr)
        : QDialog(parent), m_selectedColor(initialColor.isEmpty() ? QStringLiteral("#3B82F6") : initialColor) {
        setWindowTitle(title);
        setFixedWidth(360);
        setModal(true);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(22, 20, 22, 20);
        root->setSpacing(14);

        auto* heading = new QLabel(title, this);
        heading->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 700; color: %1;").arg(palette.textPrimary.name()));
        root->addWidget(heading);

        auto* nameLbl = new QLabel(QStringLiteral("清单名称"), this);
        nameLbl->setStyleSheet(QStringLiteral("font-size: 12px; font-weight: 600; color: %1;").arg(palette.textSecondary.name()));
        root->addWidget(nameLbl);

        m_nameEdit = new QLineEdit(initialName, this);
        m_nameEdit->setPlaceholderText(QStringLiteral("例如：产品规划、阅读书单、周末采购..."));
        m_nameEdit->setFixedHeight(36);
        root->addWidget(m_nameEdit);

        auto* colorLbl = new QLabel(QStringLiteral("主题标识色"), this);
        colorLbl->setStyleSheet(QStringLiteral("font-size: 12px; font-weight: 600; color: %1;").arg(palette.textSecondary.name()));
        root->addWidget(colorLbl);

        auto* swatchRow = new QHBoxLayout();
        swatchRow->setSpacing(10);
        const QStringList colors = Theme::presetListColors();
        for (const QString& hex : colors) {
            auto* btn = new QPushButton(this);
            btn->setFixedSize(28, 28);
            btn->setCursor(Qt::PointingHandCursor);
            m_colorBtns.append(qMakePair(hex, btn));
            connect(btn, &QPushButton::clicked, this, [this, hex]() {
                m_selectedColor = hex;
                refreshSwatches();
            });
            swatchRow->addWidget(btn);
        }
        swatchRow->addStretch();
        root->addLayout(swatchRow);
        refreshSwatches();

        auto* btnRow = new QHBoxLayout();
        btnRow->addStretch();
        auto* cancelBtn = new QPushButton(QStringLiteral("取消"), this);
        cancelBtn->setCursor(Qt::PointingHandCursor);
        cancelBtn->setFixedHeight(34);
        cancelBtn->setStyleSheet(QStringLiteral(
            "QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 8px; padding: 0 16px; font-size: 13px; }"
            "QPushButton:hover { background: %4; }")
            .arg(palette.pillBg.name(), palette.textPrimary.name(), palette.cardBorder.name(), palette.pillHoverBg.name()));
        connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

        auto* okBtn = new QPushButton(QStringLiteral("保存清单"), this);
        okBtn->setCursor(Qt::PointingHandCursor);
        okBtn->setFixedHeight(34);
        okBtn->setDefault(true);
        okBtn->setStyleSheet(QStringLiteral(
            "QPushButton { background: %1; color: #FFFFFF; border: none; border-radius: 8px; padding: 0 18px; font-size: 13px; font-weight: 600; }"
            "QPushButton:hover { background: %2; }")
            .arg(palette.accent.name(), palette.accentHover.name()));
        connect(okBtn, &QPushButton::clicked, this, [this]() {
            if (!m_nameEdit->text().trimmed().isEmpty()) {
                accept();
            } else {
                m_nameEdit->setFocus();
            }
        });

        btnRow->addWidget(cancelBtn);
        btnRow->addWidget(okBtn);
        root->addSpacing(6);
        root->addLayout(btnRow);

        m_nameEdit->setFocus();
        m_nameEdit->selectAll();
    }

    QString listName() const { return m_nameEdit->text().trimmed(); }
    QString listColor() const { return m_selectedColor; }

private:
    void refreshSwatches() {
        for (const auto& pair : m_colorBtns) {
            const bool active = (pair.first.compare(m_selectedColor, Qt::CaseInsensitive) == 0);
            pair.second->setStyleSheet(QStringLiteral(
                "QPushButton { background: %1; border: %2; border-radius: 14px; }")
                .arg(pair.first, active ? QStringLiteral("3px solid #FFFFFF") : QStringLiteral("none")));
            if (active) {
                pair.second->setIcon(VectorIcons::icon(IconKind::Check, 13, Qt::white, 2.5));
            } else {
                pair.second->setIcon(QIcon());
            }
        }
    }

    QLineEdit* m_nameEdit = nullptr;
    QString m_selectedColor;
    QVector<QPair<QString, QPushButton*>> m_colorBtns;
};

QString chineseWeekday(const QDate& d) {
    static const QStringList names = {
        QString(), QStringLiteral("星期一"), QStringLiteral("星期二"), QStringLiteral("星期三"),
        QStringLiteral("星期四"), QStringLiteral("星期五"), QStringLiteral("星期六"), QStringLiteral("星期日")
    };
    return names.value(d.dayOfWeek());
}

} // namespace

// -------------------- MainWindow --------------------

MainWindow::MainWindow(Database* db, QWidget* parent)
    : QMainWindow(parent), m_db(db) {
    setWindowTitle(QStringLiteral("拾光待办 · Lumina Todo"));
    setWindowIcon(VectorIcons::appIcon());
    setMinimumSize(900, 580);

    // Load saved theme & window settings
    const QString savedTheme = m_db->getSetting(QStringLiteral("theme"), QStringLiteral("light"));
    m_themeMode = (savedTheme == QStringLiteral("dark")) ? ThemeMode::Dark : ThemeMode::Light;
    m_palette = Theme::forMode(m_themeMode);
    m_inspectorVisible = m_db->getSetting(QStringLiteral("inspector_open"), QStringLiteral("1")) != QStringLiteral("0");

    const int w = m_db->getSetting(QStringLiteral("win_w"), QStringLiteral("1200")).toInt();
    const int h = m_db->getSetting(QStringLiteral("win_h"), QStringLiteral("760")).toInt();
    resize(qBound(900, w, 2400), qBound(580, h, 1600));

    setupUi();
    setupShortcuts();
    setupSystemTray();
    applyTheme();

    // Load daily pomodoro count
    const QString todayKey = QStringLiteral("pomo_") + QDate::currentDate().toString(Qt::ISODate);
    m_focusWidget->setCompletedTodayCount(m_db->getSetting(todayKey, QStringLiteral("0")).toInt());

    // Background reminder check every 20s
    m_reminderTimer = new QTimer(this);
    m_reminderTimer->setInterval(20000);
    connect(m_reminderTimer, &QTimer::timeout, this, &MainWindow::onCheckReminders);
    m_reminderTimer->start();

    switchView(SmartView::Today, 0);

    // Auto-select the first active task on launch if inspector is open so the UI feels rich immediately
    const auto todayTasks = m_db->queryTasks(SmartView::Today, 0, QString(), QString(), false, m_sortOrder);
    if (!todayTasks.isEmpty() && m_inspectorVisible) {
        selectTask(todayTasks.first().id, true);
    }
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi() {
    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 1. Left Sidebar
    m_sidebar = new SidebarWidget(central);
    connect(m_sidebar, &SidebarWidget::viewSelected, this, &MainWindow::switchView);
    connect(m_sidebar, &SidebarWidget::searchChanged, this, [this](const QString& txt) {
        m_searchText = txt;
        if (!txt.trimmed().isEmpty() && (m_currentView == SmartView::Calendar || m_currentView == SmartView::Focus)) {
            switchView(SmartView::All, 0);
        } else {
            refreshTaskList();
            updateViewHeader();
        }
    });
    connect(m_sidebar, &SidebarWidget::addListRequested, this, &MainWindow::onAddList);
    connect(m_sidebar, &SidebarWidget::editListRequested, this, &MainWindow::onEditList);
    connect(m_sidebar, &SidebarWidget::deleteListRequested, this, &MainWindow::onDeleteList);
    connect(m_sidebar, &SidebarWidget::toggleThemeRequested, this, [this]() {
        setThemeMode(m_themeMode == ThemeMode::Light ? ThemeMode::Dark : ThemeMode::Light, true);
    });
    connect(m_sidebar, &SidebarWidget::exportJsonRequested, this, &MainWindow::onExportJson);
    connect(m_sidebar, &SidebarWidget::exportMarkdownRequested, this, &MainWindow::onExportMarkdown);
    connect(m_sidebar, &SidebarWidget::importJsonRequested, this, &MainWindow::onImportJson);
    connect(m_sidebar, &SidebarWidget::focusBannerClicked, this, [this]() {
        switchView(SmartView::Focus, 0);
    });
    mainLayout->addWidget(m_sidebar);

    // 2. Center Stack
    m_centerStack = new QStackedWidget(central);
    mainLayout->addWidget(m_centerStack, 1);

    // 2a. Tasks Page
    m_tasksPage = new QWidget(m_centerStack);
    auto* tasksPageLay = new QVBoxLayout(m_tasksPage);
    tasksPageLay->setContentsMargins(28, 22, 28, 16);
    tasksPageLay->setSpacing(14);

    // Top View Header
    auto* headerRow = new QHBoxLayout();
    headerRow->setSpacing(12);

    auto* titleCol = new QVBoxLayout();
    titleCol->setContentsMargins(0, 0, 0, 0);
    titleCol->setSpacing(3);
    m_viewTitleLabel = new QLabel(QStringLiteral("今日待办"), m_tasksPage);
    m_viewSubLabel = new QLabel(m_tasksPage);
    titleCol->addWidget(m_viewTitleLabel);
    titleCol->addWidget(m_viewSubLabel);
    headerRow->addLayout(titleCol, 1);

    // Daily Progress Ring (visible in Today view)
    m_todayRing = new ProgressRing(m_tasksPage);
    m_todayRing->setFixedSize(46, 46);
    m_todayRing->setStrokeWidth(4.5);
    m_todayRing->setTextSizes(11);
    m_todayRing->setToolTip(QStringLiteral("今日任务完成进度"));
    headerRow->addWidget(m_todayRing);

    auto makeToolbarBtn = [this](const QString& text) {
        auto* b = new QPushButton(text, m_tasksPage);
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedHeight(32);
        return b;
    };

    m_tagFilterBtn = makeToolbarBtn(QStringLiteral(" 标签"));
    connect(m_tagFilterBtn, &QPushButton::clicked, this, &MainWindow::showTagMenu);
    headerRow->addWidget(m_tagFilterBtn);

    m_showCompBtn = makeToolbarBtn(QStringLiteral("显示已完成"));
    connect(m_showCompBtn, &QPushButton::clicked, this, [this]() {
        m_showCompleted = !m_showCompleted;
        applyTheme();
        refreshTaskList();
    });
    headerRow->addWidget(m_showCompBtn);

    m_sortBtn = makeToolbarBtn(QStringLiteral(" 排序"));
    connect(m_sortBtn, &QPushButton::clicked, this, &MainWindow::showSortMenu);
    headerRow->addWidget(m_sortBtn);

    m_clearCompBtn = makeToolbarBtn(QStringLiteral("清空已完成"));
    m_clearCompBtn->setVisible(false);
    connect(m_clearCompBtn, &QPushButton::clicked, this, &MainWindow::onClearCompleted);
    headerRow->addWidget(m_clearCompBtn);

    m_inspectorToggleBtn = new QPushButton(m_tasksPage);
    m_inspectorToggleBtn->setCursor(Qt::PointingHandCursor);
    m_inspectorToggleBtn->setFixedSize(32, 32);
    m_inspectorToggleBtn->setToolTip(QStringLiteral("显示/隐藏任务详情面板 (Ctrl+I)"));
    connect(m_inspectorToggleBtn, &QPushButton::clicked, this, [this]() {
        setInspectorOpen(!m_inspectorVisible);
    });
    headerRow->addWidget(m_inspectorToggleBtn);

    tasksPageLay->addLayout(headerRow);

    // Quick Add Bar
    m_quickAddBar = new QuickAddBar(m_tasksPage);
    connect(m_quickAddBar, &QuickAddBar::taskSubmitted, this, &MainWindow::onTaskSubmitted);
    tasksPageLay->addWidget(m_quickAddBar);

    // Scrollable Task List Area
    auto* taskScroll = new QScrollArea(m_tasksPage);
    taskScroll->setWidgetResizable(true);
    taskScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    taskScroll->setFrameShape(QFrame::NoFrame);

    m_taskListContent = new QWidget(taskScroll);
    m_taskListContent->setStyleSheet(QStringLiteral("background: transparent;"));
    m_taskListLayout = new QVBoxLayout(m_taskListContent);
    m_taskListLayout->setContentsMargins(0, 2, 4, 24);
    m_taskListLayout->setSpacing(8);

    m_emptyState = new EmptyStateWidget(m_taskListContent);
    m_emptyState->setVisible(false);
    m_taskListLayout->addWidget(m_emptyState);
    m_taskListLayout->addStretch();

    taskScroll->setWidget(m_taskListContent);
    tasksPageLay->addWidget(taskScroll, 1);

    m_centerStack->addWidget(m_tasksPage);

    // 2b. Calendar View
    m_calendarView = new CalendarView(m_centerStack);
    connect(m_calendarView, &CalendarView::monthChanged, this, [this](int y, int m) {
        m_calendarView->setMonthIndicators(y, m, m_db->getMonthTaskIndicators(y, m));
    });
    connect(m_calendarView, &CalendarView::dateSelected, this, [this](const QDate& d) {
        m_calendarView->setSelectedDayTasks(d, m_db->getTasksForDate(d, true), m_selectedTaskId);
    });
    connect(m_calendarView, &CalendarView::quickAddForDate, this, [this](const QString& title, const QDate& d) {
        Task t;
        t.title = title;
        t.dueDate = d;
        const int id = m_db->createTask(t);
        if (id > 0) {
            refreshAll();
            selectTask(id, m_inspectorVisible);
            m_toast->showMessage(QStringLiteral("已添加到 %1").arg(formatFriendlyDate(d)));
        }
    });
    connect(m_calendarView, &CalendarView::taskSelected, this, [this](int id) { selectTask(id, true); });
    connect(m_calendarView, &CalendarView::taskToggleCompleted, this, &MainWindow::onToggleTaskCompleted);
    connect(m_calendarView, &CalendarView::taskToggleStarred, this, &MainWindow::onToggleTaskStarred);
    connect(m_calendarView, &CalendarView::taskContextMenu, this, &MainWindow::onTaskContextMenu);
    m_centerStack->addWidget(m_calendarView);

    // 2c. Focus / Pomodoro View
    m_focusWidget = new FocusWidget(m_centerStack);
    connect(m_focusWidget, &FocusWidget::statusChanged, this, [this](bool running, const QString& timeText, const QString& taskTitle) {
        m_sidebar->setFocusBanner(running && m_currentView != SmartView::Focus, timeText, taskTitle);
    });
    connect(m_focusWidget, &FocusWidget::focusSessionFinished, this, [this](int boundTaskId, bool wasWork) {
        if (wasWork) {
            if (boundTaskId > 0) {
                m_db->incrementPomodoro(boundTaskId);
            }
            const QString todayKey = QStringLiteral("pomo_") + QDate::currentDate().toString(Qt::ISODate);
            const int nextCnt = m_db->getSetting(todayKey, QStringLiteral("0")).toInt() + 1;
            m_db->setSetting(todayKey, QString::number(nextCnt));
            refreshAll();
            sendDesktopNotification(QStringLiteral("拾光待办 · 专注完成"),
                                    QStringLiteral("太棒了！你刚完成一个 25 分钟深度专注，休息 5 分钟吧。"));
            m_toast->showMessage(QStringLiteral("专注番茄完成！已自动记录到今日专注统计"));
        } else {
            sendDesktopNotification(QStringLiteral("拾光待办 · 休息结束"),
                                    QStringLiteral("休息结束，准备好开始下一个专注周期了吗？"));
            m_toast->showMessage(QStringLiteral("休息结束，随时可以开启下一轮专注"));
        }
    });
    m_centerStack->addWidget(m_focusWidget);

    // 3. Right Inspector Panel
    m_inspector = new InspectorPanel(central);
    m_inspector->setVisible(m_inspectorVisible);
    connect(m_inspector, &InspectorPanel::closeRequested, this, [this]() { setInspectorOpen(false); });
    connect(m_inspector, &InspectorPanel::taskUpdated, this, &MainWindow::onTaskUpdated);
    connect(m_inspector, &InspectorPanel::toggleCompletedRequested, this, &MainWindow::onToggleTaskCompleted);
    connect(m_inspector, &InspectorPanel::deleteTaskRequested, this, &MainWindow::onDeleteTask);
    connect(m_inspector, &InspectorPanel::focusTaskRequested, this, &MainWindow::bindFocusTaskById);
    connect(m_inspector, &InspectorPanel::subtaskAdded, this, [this](int taskId, const QString& title) {
        m_db->createSubtask(taskId, title, false);
        refreshAll();
        selectTask(taskId, true);
    });
    connect(m_inspector, &InspectorPanel::subtaskToggled, this, [this](int stId, const QString& title, bool comp) {
        m_db->updateSubtask(stId, title, comp);
        refreshAll();
        if (m_selectedTaskId > 0) m_inspector->setTask(m_db->getTaskById(m_selectedTaskId));
    });
    connect(m_inspector, &InspectorPanel::subtaskDeleted, this, [this](int stId) {
        m_db->deleteSubtask(stId);
        refreshAll();
        if (m_selectedTaskId > 0) m_inspector->setTask(m_db->getTaskById(m_selectedTaskId));
    });
    mainLayout->addWidget(m_inspector);

    // Floating Toast Banner
    m_toast = new ToastBanner(central);
    connect(m_toast, &ToastBanner::actionClicked, this, &MainWindow::onUndoDelete);
}

void MainWindow::setupShortcuts() {
    auto addSc = [this](const QString& seq, auto fn) {
        auto* sc = new QShortcut(QKeySequence(seq), this);
        connect(sc, &QShortcut::activated, this, fn);
    };

    addSc(QStringLiteral("Ctrl+N"), [this]() {
        if (m_currentView == SmartView::Calendar || m_currentView == SmartView::Focus || m_currentView == SmartView::Completed) {
            switchView(SmartView::Today, 0);
        }
        m_quickAddBar->focusInput();
    });
    addSc(QStringLiteral("Ctrl+F"), [this]() { m_sidebar->focusSearch(); });
    addSc(QStringLiteral("Ctrl+I"), [this]() { setInspectorOpen(!m_inspectorVisible); });
    addSc(QStringLiteral("Ctrl+Shift+D"), [this]() {
        setThemeMode(m_themeMode == ThemeMode::Light ? ThemeMode::Dark : ThemeMode::Light, true);
    });
    addSc(QStringLiteral("Ctrl+1"), [this]() { switchView(SmartView::Today); });
    addSc(QStringLiteral("Ctrl+2"), [this]() { switchView(SmartView::Inbox); });
    addSc(QStringLiteral("Ctrl+3"), [this]() { switchView(SmartView::Upcoming); });
    addSc(QStringLiteral("Ctrl+4"), [this]() { switchView(SmartView::Starred); });
    addSc(QStringLiteral("Ctrl+5"), [this]() { switchView(SmartView::All); });
    addSc(QStringLiteral("Ctrl+6"), [this]() { switchView(SmartView::Calendar); });
    addSc(QStringLiteral("Ctrl+7"), [this]() { switchView(SmartView::Focus); });
    addSc(QStringLiteral("Escape"), [this]() {
        if (!m_searchText.isEmpty()) {
            m_sidebar->clearSearch();
        } else if (m_inspectorVisible) {
            setInspectorOpen(false);
        }
    });
}

void MainWindow::setupSystemTray() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) return;

    m_trayIcon = new QSystemTrayIcon(VectorIcons::appIcon(), this);
    m_trayIcon->setToolTip(QStringLiteral("拾光待办 · Lumina Todo"));

    auto* menu = new QMenu(this);
    QAction* showAct = menu->addAction(QStringLiteral("打开主窗口"));
    QAction* newAct  = menu->addAction(QStringLiteral("快速添加待办"));
    QAction* themeAct = menu->addAction(QStringLiteral("切换深色/浅色主题"));
    menu->addSeparator();
    QAction* quitAct = menu->addAction(QStringLiteral("退出拾光待办"));

    connect(showAct, &QAction::triggered, this, [this]() {
        showNormal();
        raise();
        activateWindow();
    });
    connect(newAct, &QAction::triggered, this, [this]() {
        showNormal();
        raise();
        activateWindow();
        switchView(SmartView::Today);
        m_quickAddBar->focusInput();
    });
    connect(themeAct, &QAction::triggered, this, [this]() {
        setThemeMode(m_themeMode == ThemeMode::Light ? ThemeMode::Dark : ThemeMode::Light, true);
    });
    connect(quitAct, &QAction::triggered, qApp, &QApplication::quit);
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger) {
            if (isVisible()) {
                hide();
            } else {
                showNormal();
                raise();
                activateWindow();
            }
        }
    });

    m_trayIcon->setContextMenu(menu);
    m_trayIcon->show();
}

void MainWindow::setThemeMode(ThemeMode mode, bool persist) {
    m_themeMode = mode;
    m_palette = Theme::forMode(mode);
    if (persist) {
        m_db->setSetting(QStringLiteral("theme"), mode == ThemeMode::Dark ? QStringLiteral("dark") : QStringLiteral("light"));
    }
    applyTheme();
}

void MainWindow::applyTheme() {
    qApp->setStyleSheet(Theme::buildStyleSheet(m_palette));

    m_sidebar->applyTheme(m_palette);
    m_quickAddBar->applyTheme(m_palette);
    m_inspector->applyTheme(m_palette);
    m_calendarView->applyTheme(m_palette);
    m_focusWidget->applyTheme(m_palette);
    m_emptyState->applyTheme(m_palette);
    m_toast->applyTheme(m_palette);

    m_viewTitleLabel->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 24px; font-weight: 700; color: %1;").arg(m_palette.textPrimary.name()));
    m_viewSubLabel->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 13px; color: %1;").arg(m_palette.textMuted.name()));

    const QString toolBtnStyle = QStringLiteral(
        "QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 8px; "
        "font-size: 12px; font-weight: 500; padding: 0 11px; }"
        "QPushButton:hover { background: %4; color: %5; }")
        .arg(m_palette.cardBg.name(), m_palette.textSecondary.name(), m_palette.cardBorder.name(),
             m_palette.pillHoverBg.name(), m_palette.textPrimary.name());

    const QString activeToolBtnStyle = QStringLiteral(
        "QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 8px; "
        "font-size: 12px; font-weight: 600; padding: 0 11px; }"
        "QPushButton:hover { background: %4; }")
        .arg(m_palette.accentSoft.name(), m_palette.accentText.name(), m_palette.accent.name(),
             m_palette.sidebarItemActive.name());

    const bool hasTagFilter = !m_tagFilter.isEmpty();
    m_tagFilterBtn->setText(hasTagFilter ? QStringLiteral(" #%1").arg(m_tagFilter) : QStringLiteral(" 标签"));
    m_tagFilterBtn->setIcon(VectorIcons::icon(IconKind::Tag, 13, hasTagFilter ? m_palette.accentText : m_palette.textSecondary, 1.8));
    m_tagFilterBtn->setStyleSheet(hasTagFilter ? activeToolBtnStyle : toolBtnStyle);

    m_showCompBtn->setText(m_showCompleted ? QStringLiteral("隐藏已完成") : QStringLiteral("显示已完成"));
    m_showCompBtn->setStyleSheet(m_showCompleted ? activeToolBtnStyle : toolBtnStyle);

    m_sortBtn->setIcon(VectorIcons::icon(IconKind::Sort, 14, m_palette.textSecondary, 1.9));
    m_sortBtn->setStyleSheet(toolBtnStyle);

    m_clearCompBtn->setIcon(VectorIcons::icon(IconKind::Trash, 13, m_palette.danger, 1.8));
    m_clearCompBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; color: %2; border: none; border-radius: 8px; "
        "font-size: 12px; font-weight: 600; padding: 0 12px; }"
        "QPushButton:hover { background: %2; color: #FFFFFF; }")
        .arg(m_palette.dangerSoft.name(), m_palette.danger.name()));

    m_inspectorToggleBtn->setIcon(VectorIcons::icon(IconKind::Inspector, 15,
                                                    m_inspectorVisible ? m_palette.accentText : m_palette.textSecondary, 1.8));
    m_inspectorToggleBtn->setStyleSheet(m_inspectorVisible ? activeToolBtnStyle : toolBtnStyle);

    // Re-tint task cards and section headers
    refreshTaskList();
    updateViewHeader();
}

void MainWindow::switchView(SmartView view, int listId) {
    m_currentView = view;
    m_currentListId = (view == SmartView::CustomList) ? listId : 0;
    m_sidebar->setActiveSelection(view, m_currentListId);

    if (view == SmartView::Calendar) {
        m_centerStack->setCurrentWidget(m_calendarView);
        refreshCalendar();
    } else if (view == SmartView::Focus) {
        m_centerStack->setCurrentWidget(m_focusWidget);
        m_sidebar->setFocusBanner(false, QString(), QString());
    } else {
        m_centerStack->setCurrentWidget(m_tasksPage);

        // Configure contextual QuickAdd defaults
        QDate defaultDue;
        int defaultList = 0;
        bool defaultStar = false;
        if (view == SmartView::Today) defaultDue = QDate::currentDate();
        else if (view == SmartView::Upcoming) defaultDue = QDate::currentDate().addDays(1);
        else if (view == SmartView::CustomList) defaultList = listId;
        else if (view == SmartView::Starred) defaultStar = true;
        m_quickAddBar->setDefaultContext(defaultDue, defaultList, defaultStar);
        m_quickAddBar->setVisible(view != SmartView::Completed);
        m_clearCompBtn->setVisible(view == SmartView::Completed);
        m_showCompBtn->setVisible(view != SmartView::Completed);

        refreshAll();
    }
}

void MainWindow::selectTask(int taskId, bool openInspector) {
    m_selectedTaskId = taskId;
    if (taskId > 0) {
        const Task t = m_db->getTaskById(taskId);
        if (t.id > 0) {
            m_inspector->setTask(t);
            if (openInspector) setInspectorOpen(true);
        } else {
            m_selectedTaskId = 0;
            m_inspector->clearTask();
        }
    } else {
        m_inspector->clearTask();
    }

    // Highlight selected card in current view
    for (int i = 0; i < m_taskListLayout->count(); ++i) {
        if (auto* card = qobject_cast<TaskItemWidget*>(m_taskListLayout->itemAt(i)->widget())) {
            card->setSelected(card->taskId() == m_selectedTaskId);
        }
    }
    if (m_currentView == SmartView::Calendar) {
        m_calendarView->setSelectedDayTasks(
            m_calendarView->selectedDate(),
            m_db->getTasksForDate(m_calendarView->selectedDate(), true),
            m_selectedTaskId);
    }
}

void MainWindow::setInspectorOpen(bool open) {
    m_inspectorVisible = open;
    m_inspector->setVisible(open);
    m_db->setSetting(QStringLiteral("inspector_open"), open ? QStringLiteral("1") : QStringLiteral("0"));
    m_inspectorToggleBtn->setIcon(VectorIcons::icon(IconKind::Inspector, 15,
                                                    m_inspectorVisible ? m_palette.accentText : m_palette.textSecondary, 1.8));
    m_toast->repositionInParent();
}

void MainWindow::bindFocusTaskById(int taskId) {
    const Task t = m_db->getTaskById(taskId);
    if (t.id > 0) {
        m_focusWidget->bindTask(t);
        switchView(SmartView::Focus, 0);
    }
}

void MainWindow::refreshAll() {
    const auto lists = m_db->getLists();
    m_sidebar->setLists(lists);
    m_sidebar->updateCounts(m_db->getViewCounts());
    m_quickAddBar->setAvailableLists(lists);
    m_inspector->setLists(lists);
    m_focusWidget->setAvailableTasks(m_db->queryTasks(SmartView::All, 0, QString(), QString(), false, SortOrder::Default));

    if (m_currentView == SmartView::Calendar) {
        refreshCalendar();
    } else if (m_currentView != SmartView::Focus) {
        refreshTaskList();
        updateViewHeader();
    }
}

void MainWindow::refreshCalendar() {
    const int y = m_calendarView->currentYear();
    const int m = m_calendarView->currentMonth();
    m_calendarView->setMonthIndicators(y, m, m_db->getMonthTaskIndicators(y, m));
    const QDate sel = m_calendarView->selectedDate();
    m_calendarView->setSelectedDayTasks(sel, m_db->getTasksForDate(sel, true), m_selectedTaskId);
}

void MainWindow::updateViewHeader() {
    const QDate today = QDate::currentDate();
    const ViewCounts counts = m_db->getViewCounts();

    QString title;
    QString sub;
    bool showRing = false;

    if (!m_searchText.trimmed().isEmpty()) {
        title = QStringLiteral("搜索结果");
        sub = QStringLiteral("关键词：「%1」").arg(m_searchText.trimmed());
    } else {
        switch (m_currentView) {
            case SmartView::Today: {
                title = QStringLiteral("今日待办");
                sub = QStringLiteral("%1月%2日 %3 · 剩余 %4 项")
                    .arg(today.month()).arg(today.day())
                    .arg(chineseWeekday(today)).arg(counts.today);
                showRing = true;
                break;
            }
            case SmartView::Inbox:
                title = QStringLiteral("收件箱");
                sub = QStringLiteral("随手记下突发灵感，稍后再整理排期 · %1 项待处理").arg(counts.inbox);
                break;
            case SmartView::Upcoming:
                title = QStringLiteral("即将到来");
                sub = QStringLiteral("未来 7 天日程总览 · %1 项计划").arg(counts.upcoming);
                break;
            case SmartView::Starred:
                title = QStringLiteral("重要星标");
                sub = QStringLiteral("优先聚焦最具价值的核心事项 · %1 项").arg(counts.starred);
                break;
            case SmartView::All:
                title = QStringLiteral("全部任务");
                sub = QStringLiteral("共 %1 项未完成，%2 项已完成").arg(counts.allActive).arg(counts.completed);
                break;
            case SmartView::Completed:
                title = QStringLiteral("已完成归档");
                sub = QStringLiteral("已累计完成 %1 项待办，继续保持好节奏").arg(counts.completed);
                break;
            case SmartView::CustomList: {
                title = QStringLiteral("自定义清单");
                int listCnt = 0;
                for (const auto& l : m_db->getLists()) {
                    if (l.id == m_currentListId) {
                        title = l.name;
                        listCnt = l.activeCount;
                        break;
                    }
                }
                sub = QStringLiteral("清单内还有 %1 项未完成待办").arg(listCnt);
                break;
            }
            default:
                break;
        }
    }

    if (!m_tagFilter.isEmpty()) {
        sub += QStringLiteral(" · 已筛选标签 #%1").arg(m_tagFilter);
    }

    m_viewTitleLabel->setText(title);
    m_viewSubLabel->setText(sub);

    m_todayRing->setVisible(showRing);
    if (showRing) {
        const int totalToday = counts.today + counts.todayCompleted;
        const qreal ratio = totalToday > 0 ? static_cast<qreal>(counts.todayCompleted) / totalToday : 1.0;
        const QColor track = m_palette.mode == ThemeMode::Dark ? QColor("#252C3D") : QColor("#E2E8F0");
        const QColor arc = (totalToday > 0 && counts.today == 0) ? m_palette.success : m_palette.accent;
        m_todayRing->setColors(track, arc, m_palette.textPrimary);
        m_todayRing->setProgress(ratio);
        m_todayRing->setCenterText(QStringLiteral("%1/%2").arg(counts.todayCompleted).arg(totalToday));
    }
}

void MainWindow::refreshTaskList() {
    // Remove all widgets except m_emptyState and stretch immediately to avoid ghost frames
    for (int i = m_taskListLayout->count() - 1; i >= 0; --i) {
        QLayoutItem* item = m_taskListLayout->itemAt(i);
        QWidget* w = item->widget();
        if (w && w != m_emptyState) {
            m_taskListLayout->removeWidget(w);
            w->hide();
            w->setParent(nullptr);
            w->deleteLater();
        }
    }

    const bool includeComp = (m_currentView == SmartView::Completed) ? true : m_showCompleted;
    const auto tasks = m_db->queryTasks(m_currentView, m_currentListId, m_searchText, m_tagFilter, includeComp, m_sortOrder);

    if (tasks.isEmpty()) {
        if (!m_searchText.trimmed().isEmpty() || !m_tagFilter.isEmpty()) {
            m_emptyState->setContent(QStringLiteral("没有找到匹配的待办事项"),
                                     QStringLiteral("试试更换搜索关键词或清除标签筛选"));
        } else if (m_currentView == SmartView::Today) {
            m_emptyState->setContent(QStringLiteral("今天的计划全部清空啦"),
                                     QStringLiteral("享受片刻轻松，或在上方记录新的灵感吧"));
        } else if (m_currentView == SmartView::Completed) {
            m_emptyState->setContent(QStringLiteral("暂无已完成任务"),
                                     QStringLiteral("勾选任意待办前的圆圈即可将其归档到这里"));
        } else {
            m_emptyState->setContent(QStringLiteral("这里还空空如也"),
                                     QStringLiteral("按 Ctrl+N 快速添加第一条待办事项"));
        }
        m_emptyState->setVisible(true);
        return;
    }

    m_emptyState->setVisible(false);

    int insertPos = 0;
    const bool showListBadge = (m_currentView != SmartView::CustomList);

    auto addSectionHeader = [&](const QString& labelText, int count, const QColor& color) {
        auto* lbl = new QLabel(QStringLiteral("%1 · %2").arg(labelText).arg(count), m_taskListContent);
        lbl->setStyleSheet(QStringLiteral(
            "background: transparent; font-size: 12px; font-weight: 600; color: %1; padding: 8px 4px 2px 4px;")
            .arg(color.name()));
        m_taskListLayout->insertWidget(insertPos++, lbl);
    };

    auto addTaskCard = [&](const Task& t) {
        auto* card = new TaskItemWidget(t, showListBadge, m_taskListContent);
        card->applyTheme(m_palette);
        card->setSelected(t.id == m_selectedTaskId);
        connect(card, &TaskItemWidget::selected, this, [this](int id) { selectTask(id, true); });
        connect(card, &TaskItemWidget::toggleCompletedRequested, this, &MainWindow::onToggleTaskCompleted);
        connect(card, &TaskItemWidget::toggleStarredRequested, this, &MainWindow::onToggleTaskStarred);
        connect(card, &TaskItemWidget::contextMenuRequested, this, &MainWindow::onTaskContextMenu);
        m_taskListLayout->insertWidget(insertPos++, card);
    };

    if (m_currentView == SmartView::Today && m_searchText.trimmed().isEmpty()) {
        QVector<Task> overdue, dueToday, completed;
        for (const auto& t : tasks) {
            if (t.completed) completed.append(t);
            else if (t.isOverdue()) overdue.append(t);
            else dueToday.append(t);
        }
        if (!overdue.isEmpty()) {
            addSectionHeader(QStringLiteral("已逾期"), overdue.size(), m_palette.danger);
            for (const auto& t : overdue) addTaskCard(t);
        }
        if (!dueToday.isEmpty()) {
            addSectionHeader(QStringLiteral("今日计划"), dueToday.size(), m_palette.textSecondary);
            for (const auto& t : dueToday) addTaskCard(t);
        }
        if (!completed.isEmpty()) {
            addSectionHeader(QStringLiteral("今日已完成"), completed.size(), m_palette.success);
            for (const auto& t : completed) addTaskCard(t);
        }
    } else if (m_currentView == SmartView::Upcoming && m_searchText.trimmed().isEmpty()) {
        QMap<QDate, QVector<Task>> byDate;
        QVector<Task> comp;
        for (const auto& t : tasks) {
            if (t.completed) comp.append(t);
            else byDate[t.dueDate].append(t);
        }
        for (auto it = byDate.constBegin(); it != byDate.constEnd(); ++it) {
            const QDate d = it.key();
            const QString hdr = QStringLiteral("%1 · %2月%3日 %4")
                .arg(formatFriendlyDate(d)).arg(d.month()).arg(d.day()).arg(chineseWeekday(d));
            addSectionHeader(hdr, it.value().size(), d == QDate::currentDate() ? m_palette.accentText : m_palette.textSecondary);
            for (const auto& t : it.value()) addTaskCard(t);
        }
        if (!comp.isEmpty()) {
            addSectionHeader(QStringLiteral("已完成"), comp.size(), m_palette.success);
            for (const auto& t : comp) addTaskCard(t);
        }
    } else if (m_currentView == SmartView::Completed) {
        for (const auto& t : tasks) addTaskCard(t);
    } else {
        QVector<Task> active, comp;
        for (const auto& t : tasks) {
            if (t.completed) comp.append(t);
            else active.append(t);
        }
        for (const auto& t : active) addTaskCard(t);
        if (!comp.isEmpty()) {
            addSectionHeader(QStringLiteral("已完成"), comp.size(), m_palette.success);
            for (const auto& t : comp) addTaskCard(t);
        }
    }
}

void MainWindow::onTaskSubmitted(const Task& draft) {
    const int newId = m_db->createTask(draft);
    if (newId > 0) {
        refreshAll();
        selectTask(newId, m_inspectorVisible);
    }
}

void MainWindow::onTaskUpdated(const Task& task) {
    m_db->updateTask(task);
    refreshAll();
}

void MainWindow::onToggleTaskCompleted(int taskId, bool completed) {
    int spawnedId = 0;
    if (m_db->setTaskCompleted(taskId, completed, &spawnedId)) {
        refreshAll();
        if (m_selectedTaskId == taskId) {
            m_inspector->setTask(m_db->getTaskById(taskId));
        }
        if (spawnedId > 0) {
            const Task next = m_db->getTaskById(spawnedId);
            m_toast->showMessage(QStringLiteral("已完成重复任务，已自动安排下次：%1").arg(formatFriendlyDate(next.dueDate)));
        }
    }
}

void MainWindow::onToggleTaskStarred(int taskId, bool starred) {
    if (m_db->setTaskStarred(taskId, starred)) {
        refreshAll();
        if (m_selectedTaskId == taskId) {
            m_inspector->setTask(m_db->getTaskById(taskId));
        }
    }
}

void MainWindow::onDeleteTask(int taskId) {
    Task backup = m_db->getTaskById(taskId);
    if (backup.id <= 0) return;

    if (m_db->deleteTask(taskId)) {
        m_lastDeletedTask = backup;
        m_hasUndoTask = true;
        if (m_selectedTaskId == taskId) {
            m_selectedTaskId = 0;
            m_inspector->clearTask();
        }
        refreshAll();
        QString shortTitle = backup.title;
        if (shortTitle.length() > 18) shortTitle = shortTitle.left(17) + QStringLiteral("…");
        m_toast->showMessage(QStringLiteral("已删除「%1」").arg(shortTitle), QStringLiteral("撤销"), 5500);
    }
}

void MainWindow::onUndoDelete() {
    if (!m_hasUndoTask) return;
    m_hasUndoTask = false;
    const int restoredId = m_db->restoreTask(m_lastDeletedTask);
    if (restoredId > 0) {
        refreshAll();
        selectTask(restoredId, m_inspectorVisible);
        m_toast->showMessage(QStringLiteral("已恢复删除的待办事项"));
    }
}

void MainWindow::onTaskContextMenu(int taskId, const QPoint& globalPos) {
    const Task t = m_db->getTaskById(taskId);
    if (t.id <= 0) return;

    QMenu menu(this);
    QAction* toggleComp = menu.addAction(t.completed ? QStringLiteral("标记为未完成") : QStringLiteral("标记为已完成"));
    QAction* toggleStar = menu.addAction(t.starred ? QStringLiteral("取消重要星标") : QStringLiteral("标为重要星标"));
    QAction* focusAct   = menu.addAction(QStringLiteral("专注处理此任务 (番茄钟)"));
    menu.addSeparator();

    QMenu* dueMenu = menu.addMenu(QStringLiteral("快速调整截止日期"));
    QAction* dueToday = dueMenu->addAction(QStringLiteral("今天"));
    QAction* dueTom   = dueMenu->addAction(QStringLiteral("明天"));
    QAction* dueWeek  = dueMenu->addAction(QStringLiteral("下周 (+7天)"));
    QAction* dueClear = dueMenu->addAction(QStringLiteral("清除截止日期"));

    QMenu* prioMenu = menu.addMenu(QStringLiteral("设置优先级"));
    QAction* pHigh = prioMenu->addAction(QStringLiteral("高优先级"));
    QAction* pMed  = prioMenu->addAction(QStringLiteral("中优先级"));
    QAction* pLow  = prioMenu->addAction(QStringLiteral("低优先级"));
    QAction* pNone = prioMenu->addAction(QStringLiteral("无优先级"));

    QMenu* listMenu = menu.addMenu(QStringLiteral("移动到清单"));
    QAction* moveInbox = listMenu->addAction(QStringLiteral("收件箱"));
    moveInbox->setData(0);
    for (const auto& l : m_db->getLists()) {
        QAction* act = listMenu->addAction(l.name);
        act->setData(l.id);
    }

    menu.addSeparator();
    QAction* dupAct = menu.addAction(QStringLiteral("创建副本"));
    QAction* delAct = menu.addAction(QStringLiteral("删除任务"));

    QAction* chosen = menu.exec(globalPos);
    if (!chosen) return;

    if (chosen == toggleComp) {
        onToggleTaskCompleted(taskId, !t.completed);
    } else if (chosen == toggleStar) {
        onToggleTaskStarred(taskId, !t.starred);
    } else if (chosen == focusAct) {
        bindFocusTaskById(taskId);
    } else if (chosen == dueToday || chosen == dueTom || chosen == dueWeek || chosen == dueClear) {
        Task u = t;
        if (chosen == dueToday) u.dueDate = QDate::currentDate();
        else if (chosen == dueTom) u.dueDate = QDate::currentDate().addDays(1);
        else if (chosen == dueWeek) u.dueDate = QDate::currentDate().addDays(7);
        else u.dueDate = QDate();
        m_db->updateTask(u);
        refreshAll();
        if (m_selectedTaskId == taskId) m_inspector->setTask(m_db->getTaskById(taskId));
    } else if (chosen == pHigh || chosen == pMed || chosen == pLow || chosen == pNone) {
        Task u = t;
        if (chosen == pHigh) u.priority = Priority::High;
        else if (chosen == pMed) u.priority = Priority::Medium;
        else if (chosen == pLow) u.priority = Priority::Low;
        else u.priority = Priority::None;
        m_db->updateTask(u);
        refreshAll();
        if (m_selectedTaskId == taskId) m_inspector->setTask(m_db->getTaskById(taskId));
    } else if (chosen->parent() == listMenu) {
        Task u = t;
        u.listId = chosen->data().toInt();
        m_db->updateTask(u);
        refreshAll();
        if (m_selectedTaskId == taskId) m_inspector->setTask(m_db->getTaskById(taskId));
    } else if (chosen == dupAct) {
        Task copy = t;
        copy.id = 0;
        copy.title = t.title + QStringLiteral(" (副本)");
        copy.completed = false;
        copy.completedAt = QDateTime();
        copy.createdAt = QDateTime::currentDateTime();
        const int newId = m_db->createTask(copy);
        refreshAll();
        selectTask(newId, m_inspectorVisible);
    } else if (chosen == delAct) {
        onDeleteTask(taskId);
    }
}

void MainWindow::onAddList() {
    ListEditDialog dlg(m_palette, QStringLiteral("新建清单"), QString(), QStringLiteral("#3B82F6"), this);
    if (dlg.exec() == QDialog::Accepted) {
        const int id = m_db->createList(dlg.listName(), dlg.listColor());
        if (id > 0) {
            refreshAll();
            switchView(SmartView::CustomList, id);
            m_toast->showMessage(QStringLiteral("已创建清单「%1」").arg(dlg.listName()));
        }
    }
}

void MainWindow::onEditList(int listId) {
    TaskList target;
    for (const auto& l : m_db->getLists()) {
        if (l.id == listId) { target = l; break; }
    }
    if (target.id <= 0) return;

    ListEditDialog dlg(m_palette, QStringLiteral("编辑清单"), target.name, target.color, this);
    if (dlg.exec() == QDialog::Accepted) {
        m_db->updateList(listId, dlg.listName(), dlg.listColor());
        refreshAll();
    }
}

void MainWindow::onDeleteList(int listId) {
    const auto ans = QMessageBox::question(
        this, QStringLiteral("删除清单"),
        QStringLiteral("确定删除该清单吗？清单内的任务不会被删除，而是自动移回收件箱。"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ans == QMessageBox::Yes) {
        m_db->deleteList(listId);
        if (m_currentView == SmartView::CustomList && m_currentListId == listId) {
            switchView(SmartView::Inbox, 0);
        } else {
            refreshAll();
        }
        m_toast->showMessage(QStringLiteral("已删除清单，原有任务已移至收件箱"));
    }
}

void MainWindow::onExportJson() {
    const QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                                + QStringLiteral("/lumina-todo-backup-%1.json")
                                      .arg(QDate::currentDate().toString(QStringLiteral("yyyyMMdd")));
    const QString file = QFileDialog::getSaveFileName(this, QStringLiteral("导出 JSON 备份"), defaultPath, QStringLiteral("JSON 文件 (*.json)"));
    if (file.isEmpty()) return;

    QFile f(file);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(m_db->exportToJson());
        f.close();
        m_toast->showMessage(QStringLiteral("已成功导出 JSON 备份文件"));
    }
}

void MainWindow::onExportMarkdown() {
    const QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                                + QStringLiteral("/lumina-todo-%1.md")
                                      .arg(QDate::currentDate().toString(QStringLiteral("yyyyMMdd")));
    const QString file = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Markdown 清单"), defaultPath, QStringLiteral("Markdown 文件 (*.md)"));
    if (file.isEmpty()) return;

    QFile f(file);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        f.write(m_db->exportToMarkdown().toUtf8());
        f.close();
        m_toast->showMessage(QStringLiteral("已成功导出 Markdown 清单"));
    }
}

void MainWindow::onImportJson() {
    const QString file = QFileDialog::getOpenFileName(this, QStringLiteral("从 JSON 备份导入"), QString(), QStringLiteral("JSON 文件 (*.json)"));
    if (file.isEmpty()) return;

    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) return;
    int imported = 0;
    QString err;
    if (m_db->importFromJson(f.readAll(), &imported, &err)) {
        refreshAll();
        m_toast->showMessage(QStringLiteral("已成功导入 %1 项待办任务").arg(imported));
    } else {
        QMessageBox::warning(this, QStringLiteral("导入失败"), err);
    }
}

void MainWindow::onClearCompleted() {
    const auto ans = QMessageBox::question(
        this, QStringLiteral("清空已完成"),
        QStringLiteral("确定永久删除所有已完成的待办事项吗？此操作无法撤销。"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ans == QMessageBox::Yes) {
        const int removed = m_db->clearCompletedTasks();
        m_selectedTaskId = 0;
        m_inspector->clearTask();
        refreshAll();
        m_toast->showMessage(QStringLiteral("已清空 %1 项已完成任务").arg(removed));
    }
}

void MainWindow::showSortMenu() {
    QMenu menu(this);
    auto addOpt = [&](const QString& label, SortOrder order) {
        QAction* act = menu.addAction(label);
        act->setCheckable(true);
        act->setChecked(m_sortOrder == order);
        act->setData(static_cast<int>(order));
    };
    addOpt(QStringLiteral("智能默认（星标与优先级优先）"), SortOrder::Default);
    addOpt(QStringLiteral("按优先级（高 → 低）"), SortOrder::PriorityDesc);
    addOpt(QStringLiteral("按截止日期（近 → 远）"), SortOrder::DueDateAsc);
    addOpt(QStringLiteral("按创建时间（新 → 旧）"), SortOrder::CreatedDesc);

    QAction* chosen = menu.exec(m_sortBtn->mapToGlobal(QPoint(0, m_sortBtn->height() + 4)));
    if (chosen) {
        m_sortOrder = static_cast<SortOrder>(chosen->data().toInt());
        refreshTaskList();
    }
}

void MainWindow::showTagMenu() {
    QMenu menu(this);
    QAction* clearAct = menu.addAction(QStringLiteral("全部标签（取消筛选）"));
    clearAct->setCheckable(true);
    clearAct->setChecked(m_tagFilter.isEmpty());

    const QStringList tags = m_db->getAllTags();
    if (!tags.isEmpty()) {
        menu.addSeparator();
        for (const QString& t : tags) {
            QAction* act = menu.addAction(QStringLiteral("#") + t);
            act->setCheckable(true);
            act->setChecked(m_tagFilter == t);
            act->setData(t);
        }
    }

    QAction* chosen = menu.exec(m_tagFilterBtn->mapToGlobal(QPoint(0, m_tagFilterBtn->height() + 4)));
    if (!chosen) return;
    m_tagFilter = (chosen == clearAct) ? QString() : chosen->data().toString();
    applyTheme();
}

void MainWindow::onCheckReminders() {
    const QDate today = QDate::currentDate();
    const QString hhmm = QTime::currentTime().toString(QStringLiteral("HH:mm"));
    const auto due = m_db->getDueReminders(today, hhmm);
    for (const auto& t : due) {
        const QString key = QStringLiteral("%1_%2_%3").arg(today.toString(Qt::ISODate)).arg(t.id).arg(hhmm);
        if (m_notifiedKeys.contains(key)) continue;
        m_notifiedKeys.insert(key);

        sendDesktopNotification(QStringLiteral("拾光待办 · 日程提醒"),
                                QStringLiteral("【%1】%2").arg(hhmm, t.title));
        m_toast->showMessage(QStringLiteral("提醒时间到：%1").arg(t.title), QString(), 6500);
    }
}

void MainWindow::sendDesktopNotification(const QString& title, const QString& body) {
    if (m_trayIcon && m_trayIcon->isVisible()) {
        m_trayIcon->showMessage(title, body, QSystemTrayIcon::Information, 5000);
    }
#ifdef Q_OS_LINUX
    QProcess::startDetached(QStringLiteral("notify-send"), {QStringLiteral("-a"), QStringLiteral("拾光待办"), title, body});
#endif
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    if (m_toast) m_toast->repositionInParent();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    m_db->setSetting(QStringLiteral("win_w"), QString::number(width()));
    m_db->setSetting(QStringLiteral("win_h"), QString::number(height()));
    event->accept();
}

} // namespace lumina
