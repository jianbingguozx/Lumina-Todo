#include "InspectorPanel.h"
#include "VectorIcons.h"

#include <QCalendarWidget>
#include <QDialog>
#include <QHBoxLayout>
#include <QMenu>
#include <QPainter>
#include <QRegularExpression>
#include <QScrollArea>
#include <QWidgetAction>

namespace lumina {

namespace {

class CleanComboBox : public QComboBox {
public:
    explicit CleanComboBox(QWidget* parent = nullptr) : QComboBox(parent) {}
    void setArrowColor(const QColor& c) { m_arrowColor = c; update(); }

protected:
    void paintEvent(QPaintEvent* event) override {
        QComboBox::paintEvent(event);
        QPainter p(this);
        VectorIcons::paint(p, IconKind::ChevronDown,
                           QRectF(width() - 22, (height() - 12) * 0.5, 12, 12),
                           m_arrowColor, 2.0);
    }

private:
    QColor m_arrowColor = QColor("#64748B");
};

} // namespace

InspectorPanel::InspectorPanel(QWidget* parent) : QWidget(parent) {
    setFixedWidth(348);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Top Header
    auto* header = new QWidget(this);
    header->setFixedHeight(56);
    auto* hLayout = new QHBoxLayout(header);
    hLayout->setContentsMargins(18, 12, 14, 8);
    hLayout->setSpacing(8);

    m_headerTitle = new QLabel(QStringLiteral("任务详情"), header);
    hLayout->addWidget(m_headerTitle);
    hLayout->addStretch();

    m_focusBtn = new QPushButton(QStringLiteral(" 专注"), header);
    m_focusBtn->setCursor(Qt::PointingHandCursor);
    m_focusBtn->setFixedHeight(28);
    m_focusBtn->setToolTip(QStringLiteral("使用番茄钟专注处理此任务"));
    connect(m_focusBtn, &QPushButton::clicked, this, [this]() {
        if (m_task.id > 0) emit focusTaskRequested(m_task.id);
    });
    hLayout->addWidget(m_focusBtn);

    m_closeBtn = new QPushButton(header);
    m_closeBtn->setCursor(Qt::PointingHandCursor);
    m_closeBtn->setFixedSize(28, 28);
    m_closeBtn->setToolTip(QStringLiteral("关闭详情面板 (Esc)"));
    connect(m_closeBtn, &QPushButton::clicked, this, &InspectorPanel::closeRequested);
    hLayout->addWidget(m_closeBtn);

    root->addWidget(header);

    // Empty State placeholder
    m_emptyState = new QWidget(this);
    auto* emptyLay = new QVBoxLayout(m_emptyState);
    emptyLay->setAlignment(Qt::AlignCenter);
    m_emptyLabel = new QLabel(QStringLiteral("选择一项待办以查看或编辑详情"), m_emptyState);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);
    emptyLay->addWidget(m_emptyLabel);
    root->addWidget(m_emptyState, 1);

    // Scrollable editor area
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFrameShape(QFrame::NoFrame);
    m_editorScroll = scroll;

    auto* body = new QWidget(scroll);
    body->setStyleSheet(QStringLiteral("background: transparent;"));
    auto* bodyLay = new QVBoxLayout(body);
    bodyLay->setContentsMargins(18, 6, 18, 16);
    bodyLay->setSpacing(12);
    bodyLay->setSizeConstraint(QLayout::SetMinimumSize);

    // Helper for clean label+content groups with tight internal spacing
    auto makeGroup = [&](QVBoxLayout*& outGroup) {
        outGroup = new QVBoxLayout();
        outGroup->setContentsMargins(0, 0, 0, 0);
        outGroup->setSpacing(6);
        bodyLay->addLayout(outGroup);
    };

    // 1. Title Row (Complete circle + Title + Star)
    auto* titleRow = new QHBoxLayout();
    titleRow->setSpacing(8);

    m_completeBtn = new QPushButton(body);
    m_completeBtn->setCursor(Qt::PointingHandCursor);
    m_completeBtn->setFixedSize(28, 28);
    connect(m_completeBtn, &QPushButton::clicked, this, [this]() {
        if (m_task.id > 0) emit toggleCompletedRequested(m_task.id, !m_task.completed);
    });
    titleRow->addWidget(m_completeBtn);

    m_titleEdit = new QLineEdit(body);
    m_titleEdit->setPlaceholderText(QStringLiteral("任务标题..."));
    m_titleEdit->setFixedHeight(34);
    connect(m_titleEdit, &QLineEdit::editingFinished, this, &InspectorPanel::commitChanges);
    titleRow->addWidget(m_titleEdit, 1);

    m_starBtn = new QPushButton(body);
    m_starBtn->setCursor(Qt::PointingHandCursor);
    m_starBtn->setFixedSize(28, 28);
    connect(m_starBtn, &QPushButton::clicked, this, [this]() {
        if (m_task.id <= 0) return;
        m_task.starred = !m_task.starred;
        updateStatusButtons();
        commitChanges();
    });
    titleRow->addWidget(m_starBtn);
    bodyLay->addLayout(titleRow);

    // 2. Notes
    QVBoxLayout* notesGroup = nullptr;
    makeGroup(notesGroup);
    m_notesLabel = new QLabel(QStringLiteral("备注"), body);
    notesGroup->addWidget(m_notesLabel);

    m_notesEdit = new QPlainTextEdit(body);
    m_notesEdit->setPlaceholderText(QStringLiteral("添加详细说明、会议纪要或参考链接..."));
    m_notesEdit->setFixedHeight(78);
    m_notesEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(m_notesEdit, &QPlainTextEdit::textChanged, this, [this]() {
        if (!m_loading && m_task.id > 0) {
            m_task.notes = m_notesEdit->toPlainText();
            emit taskUpdated(m_task);
        }
    });
    notesGroup->addWidget(m_notesEdit);

    // 3. Subtasks
    QVBoxLayout* subGroup = nullptr;
    makeGroup(subGroup);
    m_subtaskLabel = new QLabel(QStringLiteral("子任务步骤"), body);
    subGroup->addWidget(m_subtaskLabel);

    m_subtaskListWidget = new QWidget(body);
    m_subtaskListWidget->setStyleSheet(QStringLiteral("background: transparent;"));
    m_subtaskListWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    m_subtaskLayout = new QVBoxLayout(m_subtaskListWidget);
    m_subtaskLayout->setContentsMargins(0, 0, 0, 0);
    m_subtaskLayout->setSpacing(5);
    m_subtaskLayout->setSizeConstraint(QLayout::SetMinimumSize);
    subGroup->addWidget(m_subtaskListWidget);

    m_newSubtaskEdit = new QLineEdit(body);
    m_newSubtaskEdit->setPlaceholderText(QStringLiteral("+ 添加子任务，按 Enter 确认"));
    m_newSubtaskEdit->setFixedHeight(32);
    connect(m_newSubtaskEdit, &QLineEdit::returnPressed, this, [this]() {
        const QString t = m_newSubtaskEdit->text().trimmed();
        if (!t.isEmpty() && m_task.id > 0) {
            m_newSubtaskEdit->clear();
            emit subtaskAdded(m_task.id, t);
        }
    });
    subGroup->addWidget(m_newSubtaskEdit);

    // 4. Schedule Section (Due Date + Reminder + Recurrence)
    QVBoxLayout* schedGroup = nullptr;
    makeGroup(schedGroup);
    m_scheduleLabel = new QLabel(QStringLiteral("时间与排期"), body);
    schedGroup->addWidget(m_scheduleLabel);

    auto* dueTopRow = new QHBoxLayout();
    dueTopRow->setSpacing(6);
    m_dueValueLabel = new QLabel(QStringLiteral("未设置截止日期"), body);
    dueTopRow->addWidget(m_dueValueLabel, 1);
    m_dueClearBtn = new QPushButton(QStringLiteral("清除"), body);
    m_dueClearBtn->setCursor(Qt::PointingHandCursor);
    m_dueClearBtn->setFixedHeight(22);
    connect(m_dueClearBtn, &QPushButton::clicked, this, [this]() {
        m_task.dueDate = QDate();
        updateDueDateDisplay();
        commitChanges();
    });
    dueTopRow->addWidget(m_dueClearBtn);
    schedGroup->addLayout(dueTopRow);

    auto* dueQuickRow = new QHBoxLayout();
    dueQuickRow->setSpacing(6);
    auto makeSmallPill = [&](const QString& text) {
        auto* b = new QPushButton(text, body);
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedHeight(28);
        return b;
    };
    m_dueTodayBtn    = makeSmallPill(QStringLiteral("今天"));
    m_dueTomBtn      = makeSmallPill(QStringLiteral("明天"));
    m_dueNextWeekBtn = makeSmallPill(QStringLiteral("下周"));
    m_duePickBtn     = makeSmallPill(QStringLiteral("日历..."));

    connect(m_dueTodayBtn, &QPushButton::clicked, this, [this]() {
        m_task.dueDate = QDate::currentDate();
        updateDueDateDisplay();
        commitChanges();
    });
    connect(m_dueTomBtn, &QPushButton::clicked, this, [this]() {
        m_task.dueDate = QDate::currentDate().addDays(1);
        updateDueDateDisplay();
        commitChanges();
    });
    connect(m_dueNextWeekBtn, &QPushButton::clicked, this, [this]() {
        m_task.dueDate = QDate::currentDate().addDays(7);
        updateDueDateDisplay();
        commitChanges();
    });
    connect(m_duePickBtn, &QPushButton::clicked, this, &InspectorPanel::showCalendarPicker);

    dueQuickRow->addWidget(m_dueTodayBtn, 1);
    dueQuickRow->addWidget(m_dueTomBtn, 1);
    dueQuickRow->addWidget(m_dueNextWeekBtn, 1);
    dueQuickRow->addWidget(m_duePickBtn, 1);
    schedGroup->addLayout(dueQuickRow);

    // Reminder + Recurrence row
    auto* remRecRow = new QHBoxLayout();
    remRecRow->setSpacing(8);

    m_reminderEdit = new QLineEdit(body);
    m_reminderEdit->setPlaceholderText(QStringLiteral("提醒 HH:mm"));
    m_reminderEdit->setFixedHeight(32);
    m_reminderEdit->setMaximumWidth(116);
    m_reminderEdit->setToolTip(QStringLiteral("输入24小时制提醒时间，例如 15:30"));
    connect(m_reminderEdit, &QLineEdit::editingFinished, this, [this]() {
        if (m_loading) return;
        QString raw = m_reminderEdit->text().trimmed();
        raw.replace(QStringLiteral("："), QStringLiteral(":"));
        static const QRegularExpression rx(QStringLiteral("^([01]?\\d|2[0-3]):([0-5]\\d)$"));
        const auto m = rx.match(raw);
        if (raw.isEmpty()) {
            m_task.reminderTime.clear();
            commitChanges();
        } else if (m.hasMatch()) {
            m_task.reminderTime = QStringLiteral("%1:%2")
                .arg(m.captured(1).toInt(), 2, 10, QLatin1Char('0'))
                .arg(m.captured(2));
            m_reminderEdit->setText(m_task.reminderTime);
            commitChanges();
        } else {
            m_reminderEdit->setText(m_task.reminderTime);
        }
    });
    remRecRow->addWidget(m_reminderEdit);

    m_reminderClearBtn = new QPushButton(body);
    m_reminderClearBtn->setCursor(Qt::PointingHandCursor);
    m_reminderClearBtn->setFixedSize(28, 32);
    m_reminderClearBtn->setToolTip(QStringLiteral("清除提醒时间"));
    connect(m_reminderClearBtn, &QPushButton::clicked, this, [this]() {
        m_reminderEdit->clear();
        m_task.reminderTime.clear();
        commitChanges();
    });
    remRecRow->addWidget(m_reminderClearBtn);

    m_recurrenceCombo = new CleanComboBox(body);
    m_recurrenceCombo->setFixedHeight(32);
    m_recurrenceCombo->addItem(QStringLiteral("不重复"), static_cast<int>(Recurrence::None));
    m_recurrenceCombo->addItem(QStringLiteral("每天重复"), static_cast<int>(Recurrence::Daily));
    m_recurrenceCombo->addItem(QStringLiteral("每周重复"), static_cast<int>(Recurrence::Weekly));
    m_recurrenceCombo->addItem(QStringLiteral("每月重复"), static_cast<int>(Recurrence::Monthly));
    connect(m_recurrenceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (m_loading) return;
        m_task.recurrence = static_cast<Recurrence>(m_recurrenceCombo->currentData().toInt());
        commitChanges();
    });
    remRecRow->addWidget(m_recurrenceCombo, 1);
    schedGroup->addLayout(remRecRow);

    // 5. Priority segmented control
    QVBoxLayout* prioGroup = nullptr;
    makeGroup(prioGroup);
    auto* prioTitle = new QLabel(QStringLiteral("优先级"), body);
    prioTitle->setObjectName(QStringLiteral("sectionLabel"));
    prioGroup->addWidget(prioTitle);

    auto* prioRow = new QHBoxLayout();
    prioRow->setSpacing(6);
    m_prioNoneBtn = makeSmallPill(QStringLiteral("无"));
    m_prioLowBtn  = makeSmallPill(QStringLiteral("低"));
    m_prioMedBtn  = makeSmallPill(QStringLiteral("中"));
    m_prioHighBtn = makeSmallPill(QStringLiteral("高"));

    auto bindPrio = [this](QPushButton* btn, Priority p) {
        connect(btn, &QPushButton::clicked, this, [this, p]() {
            m_task.priority = p;
            updatePriorityButtons();
            updateStatusButtons();
            commitChanges();
        });
    };
    bindPrio(m_prioNoneBtn, Priority::None);
    bindPrio(m_prioLowBtn, Priority::Low);
    bindPrio(m_prioMedBtn, Priority::Medium);
    bindPrio(m_prioHighBtn, Priority::High);

    prioRow->addWidget(m_prioNoneBtn, 1);
    prioRow->addWidget(m_prioLowBtn, 1);
    prioRow->addWidget(m_prioMedBtn, 1);
    prioRow->addWidget(m_prioHighBtn, 1);
    prioGroup->addLayout(prioRow);

    // 6. List selector
    QVBoxLayout* listGroup = nullptr;
    makeGroup(listGroup);
    auto* listTitle = new QLabel(QStringLiteral("所属清单"), body);
    listTitle->setObjectName(QStringLiteral("sectionLabel"));
    listGroup->addWidget(listTitle);

    m_listCombo = new CleanComboBox(body);
    m_listCombo->setFixedHeight(34);
    connect(m_listCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        if (m_loading) return;
        m_task.listId = m_listCombo->currentData().toInt();
        commitChanges();
    });
    listGroup->addWidget(m_listCombo);

    // 7. Tags
    QVBoxLayout* tagGroup = nullptr;
    makeGroup(tagGroup);
    auto* tagTitle = new QLabel(QStringLiteral("标签"), body);
    tagTitle->setObjectName(QStringLiteral("sectionLabel"));
    tagGroup->addWidget(tagTitle);

    m_tagsContainer = new QWidget(body);
    m_tagsContainer->setStyleSheet(QStringLiteral("background: transparent;"));
    m_tagsGridLayout = new QGridLayout(m_tagsContainer);
    m_tagsGridLayout->setContentsMargins(0, 0, 0, 0);
    m_tagsGridLayout->setHorizontalSpacing(6);
    m_tagsGridLayout->setVerticalSpacing(6);
    tagGroup->addWidget(m_tagsContainer);

    m_newTagEdit = new QLineEdit(body);
    m_newTagEdit->setPlaceholderText(QStringLiteral("+ 输入标签名并按 Enter 添加"));
    m_newTagEdit->setFixedHeight(32);
    connect(m_newTagEdit, &QLineEdit::returnPressed, this, [this]() {
        const QString raw = m_newTagEdit->text().trimmed();
        if (raw.isEmpty() || m_task.id <= 0) return;
        const QStringList parts = raw.split(QRegularExpression(QStringLiteral("[,，\\s]+")), Qt::SkipEmptyParts);
        bool added = false;
        for (const QString& p : parts) {
            if (!m_task.tags.contains(p)) {
                m_task.tags.append(p);
                added = true;
            }
        }
        m_newTagEdit->clear();
        if (added) {
            rebuildTags();
            commitChanges();
        }
    });
    tagGroup->addWidget(m_newTagEdit);

    bodyLay->addStretch();
    scroll->setWidget(body);
    root->addWidget(scroll, 1);

    // Sticky Footer with subtle top hairline divider
    auto* footer = new QWidget(this);
    footer->setObjectName(QStringLiteral("inspectorFooter"));
    footer->setFixedHeight(52);
    auto* fLay = new QHBoxLayout(footer);
    fLay->setContentsMargins(18, 6, 16, 10);

    m_createdLabel = new QLabel(footer);
    fLay->addWidget(m_createdLabel, 1);

    m_deleteBtn = new QPushButton(QStringLiteral(" 删除"), footer);
    m_deleteBtn->setCursor(Qt::PointingHandCursor);
    m_deleteBtn->setFixedHeight(30);
    connect(m_deleteBtn, &QPushButton::clicked, this, [this]() {
        if (m_task.id > 0) emit deleteTaskRequested(m_task.id);
    });
    fLay->addWidget(m_deleteBtn);

    root->addWidget(footer);

    clearTask();
}

void InspectorPanel::applyTheme(const ThemePalette& palette) {
    m_palette = palette;

    m_headerTitle->setStyleSheet(QStringLiteral(
        "background: transparent; font-size: 14px; font-weight: 700; color: %1;").arg(palette.textPrimary.name()));

    m_focusBtn->setIcon(VectorIcons::icon(IconKind::Focus, 14, palette.accentText, 1.9));
    m_focusBtn->setIconSize(QSize(14, 14));
    m_focusBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; color: %2; border: none; border-radius: 7px; "
        "font-size: 12px; font-weight: 600; padding: 0 10px; }"
        "QPushButton:hover { background: %3; }")
        .arg(palette.accentSoft.name(), palette.accentText.name(), palette.sidebarItemActive.name()));

    m_closeBtn->setIcon(VectorIcons::icon(IconKind::Close, 14, palette.textSecondary, 1.9));
    m_closeBtn->setIconSize(QSize(14, 14));
    m_closeBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; border-radius: 7px; }"
        "QPushButton:hover { background: %1; }").arg(palette.pillHoverBg.name()));

    m_emptyLabel->setStyleSheet(QStringLiteral("background: transparent; color: %1; font-size: 13px;").arg(palette.textMuted.name()));

    const QString secStyle = QStringLiteral(
        "background: transparent; font-size: 11px; font-weight: 600; color: %1;").arg(palette.textMuted.name());
    m_notesLabel->setStyleSheet(secStyle);
    m_subtaskLabel->setStyleSheet(secStyle);
    m_scheduleLabel->setStyleSheet(secStyle);
    for (QLabel* lbl : findChildren<QLabel*>(QStringLiteral("sectionLabel"))) {
        lbl->setStyleSheet(secStyle);
    }

    m_titleEdit->setStyleSheet(QStringLiteral(
        "QLineEdit { background: %1; color: %2; border: 1px solid %3; border-radius: 9px; "
        "font-size: 14px; font-weight: 600; padding: 5px 10px; }"
        "QLineEdit:focus { border: 1px solid %4; }")
        .arg(palette.inputBg.name(), palette.textPrimary.name(), palette.inputBorder.name(), palette.accent.name()));

    const QString quickBtnStyle = QStringLiteral(
        "QPushButton { background: %1; color: %2; border: none; border-radius: 7px; font-size: 12px; font-weight: 500; }"
        "QPushButton:hover { background: %3; color: %4; }")
        .arg(palette.pillBg.name(), palette.textSecondary.name(), palette.pillHoverBg.name(), palette.textPrimary.name());
    m_dueTodayBtn->setStyleSheet(quickBtnStyle);
    m_dueTomBtn->setStyleSheet(quickBtnStyle);
    m_dueNextWeekBtn->setStyleSheet(quickBtnStyle);
    m_duePickBtn->setStyleSheet(quickBtnStyle);

    m_dueClearBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; color: %1; border: none; font-size: 11px; padding: 0 6px; }"
        "QPushButton:hover { color: %2; }").arg(palette.textMuted.name(), palette.danger.name()));

    m_reminderClearBtn->setIcon(VectorIcons::icon(IconKind::Close, 12, palette.textMuted, 1.8));
    m_reminderClearBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; border: none; border-radius: 7px; }"
        "QPushButton:hover { background: %2; }").arg(palette.pillBg.name(), palette.pillHoverBg.name()));

    m_createdLabel->setStyleSheet(QStringLiteral("background: transparent; font-size: 11px; color: %1;").arg(palette.textMuted.name()));
    if (auto* footer = findChild<QWidget*>(QStringLiteral("inspectorFooter"))) {
        footer->setStyleSheet(QStringLiteral(
            "#inspectorFooter { background: %1; border-top: 1px solid %2; }")
            .arg(palette.inspectorBg.name(), palette.divider.name()));
    }
    if (auto* cb = dynamic_cast<CleanComboBox*>(m_recurrenceCombo)) cb->setArrowColor(palette.textMuted);
    if (auto* cb = dynamic_cast<CleanComboBox*>(m_listCombo)) cb->setArrowColor(palette.textMuted);

    m_deleteBtn->setIcon(VectorIcons::icon(IconKind::Trash, 14, palette.danger, 1.8));
    m_deleteBtn->setIconSize(QSize(14, 14));
    m_deleteBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: %1; color: %2; border: none; border-radius: 7px; font-size: 12px; font-weight: 500; padding: 0 10px; }"
        "QPushButton:hover { background: %2; color: #FFFFFF; }")
        .arg(palette.dangerSoft.name(), palette.danger.name()));

    updateStatusButtons();
    updatePriorityButtons();
    updateDueDateDisplay();
    rebuildSubtasks();
    rebuildTags();
    update();
}

void InspectorPanel::setLists(const QVector<TaskList>& lists) {
    m_lists = lists;
    m_loading = true;
    m_listCombo->clear();
    m_listCombo->addItem(VectorIcons::icon(IconKind::Inbox, 13, m_palette.textSecondary), QStringLiteral("收件箱"), 0);
    for (const auto& l : m_lists) {
        QPixmap dot(12, 12);
        dot.fill(Qt::transparent);
        QPainter dp(&dot);
        dp.setRenderHint(QPainter::Antialiasing, true);
        dp.setPen(Qt::NoPen);
        dp.setBrush(QColor(l.color));
        dp.drawEllipse(2, 2, 8, 8);
        m_listCombo->addItem(QIcon(dot), l.name, l.id);
    }
    const int idx = m_listCombo->findData(m_task.listId);
    if (idx >= 0) m_listCombo->setCurrentIndex(idx);
    m_loading = false;
}

void InspectorPanel::setTask(const Task& task) {
    m_loading = true;
    m_task = task;

    m_emptyState->setVisible(false);
    m_editorScroll->setVisible(true);
    m_focusBtn->setVisible(true);
    m_deleteBtn->setVisible(true);

    m_titleEdit->setText(task.title);
    if (m_notesEdit->toPlainText() != task.notes) {
        m_notesEdit->setPlainText(task.notes);
    }
    m_reminderEdit->setText(task.reminderTime);

    const int recIdx = m_recurrenceCombo->findData(static_cast<int>(task.recurrence));
    m_recurrenceCombo->setCurrentIndex(recIdx >= 0 ? recIdx : 0);

    const int listIdx = m_listCombo->findData(task.listId);
    m_listCombo->setCurrentIndex(listIdx >= 0 ? listIdx : 0);

    if (task.createdAt.isValid()) {
        m_createdLabel->setText(QStringLiteral("创建于 %1").arg(task.createdAt.toString(QStringLiteral("MM月dd日 HH:mm"))));
    } else {
        m_createdLabel->clear();
    }

    updateStatusButtons();
    updateDueDateDisplay();
    updatePriorityButtons();
    rebuildSubtasks();
    rebuildTags();
    m_loading = false;
}

void InspectorPanel::clearTask() {
    m_task = Task();
    m_emptyState->setVisible(true);
    m_editorScroll->setVisible(false);
    m_focusBtn->setVisible(false);
    m_deleteBtn->setVisible(false);
    m_createdLabel->clear();
}

void InspectorPanel::commitChanges() {
    if (m_loading || m_task.id <= 0) return;
    const QString title = m_titleEdit->text().trimmed();
    if (!title.isEmpty()) {
        m_task.title = title;
    }
    m_task.notes = m_notesEdit->toPlainText();
    emit taskUpdated(m_task);
}

void InspectorPanel::updateStatusButtons() {
    if (m_task.completed) {
        m_completeBtn->setIcon(VectorIcons::icon(IconKind::Check, 14, Qt::white, 2.5));
        m_completeBtn->setStyleSheet(QStringLiteral(
            "QPushButton { background: %1; border: none; border-radius: 14px; }").arg(m_palette.success.name()));
    } else {
        QColor ring = m_palette.textMuted;
        if (m_task.priority == Priority::High) ring = m_palette.danger;
        else if (m_task.priority == Priority::Medium) ring = m_palette.warning;
        else if (m_task.priority == Priority::Low) ring = m_palette.accent;

        m_completeBtn->setIcon(QIcon());
        m_completeBtn->setStyleSheet(QStringLiteral(
            "QPushButton { background: transparent; border: 2px solid %1; border-radius: 14px; }"
            "QPushButton:hover { background: %2; }").arg(ring.name(), m_palette.accentSoft.name()));
    }

    m_starBtn->setIcon(VectorIcons::icon(m_task.starred ? IconKind::StarFilled : IconKind::Star, 16,
                                         m_task.starred ? m_palette.starColor : m_palette.textMuted, 1.8));
    m_starBtn->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; border-radius: 7px; }"
        "QPushButton:hover { background: %1; }").arg(m_palette.pillHoverBg.name()));
}

void InspectorPanel::updateDueDateDisplay() {
    if (m_task.dueDate.isValid()) {
        const QString full = QStringLiteral("%1 (%2)")
            .arg(formatFriendlyDate(m_task.dueDate), m_task.dueDate.toString(QStringLiteral("yyyy-MM-dd")));
        m_dueValueLabel->setText(full);
        const QColor col = m_task.isOverdue() ? m_palette.danger : m_palette.accentText;
        m_dueValueLabel->setStyleSheet(QStringLiteral(
            "background: transparent; font-size: 13px; font-weight: 600; color: %1;").arg(col.name()));
        m_dueClearBtn->setVisible(true);
    } else {
        m_dueValueLabel->setText(QStringLiteral("未设置截止日期"));
        m_dueValueLabel->setStyleSheet(QStringLiteral(
            "background: transparent; font-size: 12px; color: %1;").arg(m_palette.textMuted.name()));
        m_dueClearBtn->setVisible(false);
    }
}

void InspectorPanel::updatePriorityButtons() {
    auto styleBtn = [this](QPushButton* b, bool active, const QColor& fg, const QColor& bg) {
        if (active) {
            b->setStyleSheet(QStringLiteral(
                "QPushButton { background: %1; color: %2; border: 1px solid %2; border-radius: 7px; "
                "font-size: 12px; font-weight: 600; }").arg(bg.name(), fg.name()));
        } else {
            b->setStyleSheet(QStringLiteral(
                "QPushButton { background: %1; color: %2; border: 1px solid transparent; border-radius: 7px; font-size: 12px; }"
                "QPushButton:hover { background: %3; }")
                .arg(m_palette.pillBg.name(), m_palette.textSecondary.name(), m_palette.pillHoverBg.name()));
        }
    };

    styleBtn(m_prioNoneBtn, m_task.priority == Priority::None, m_palette.textPrimary, m_palette.sidebarItemActive);
    styleBtn(m_prioLowBtn,  m_task.priority == Priority::Low,  m_palette.accent, m_palette.accentSoft);
    styleBtn(m_prioMedBtn,  m_task.priority == Priority::Medium, m_palette.warning, m_palette.warningSoft);
    styleBtn(m_prioHighBtn, m_task.priority == Priority::High, m_palette.danger, m_palette.dangerSoft);
}

void InspectorPanel::rebuildSubtasks() {
    while (QLayoutItem* it = m_subtaskLayout->takeAt(0)) {
        if (QWidget* w = it->widget()) {
            w->hide();
            w->setParent(nullptr);
            w->deleteLater();
        }
        delete it;
    }

    const int done = m_task.completedSubtaskCount();
    const int total = m_task.subtasks.size();
    m_subtaskLabel->setText(total > 0
        ? QStringLiteral("子任务步骤 (%1/%2)").arg(done).arg(total)
        : QStringLiteral("子任务步骤"));
    m_subtaskListWidget->setVisible(total > 0);

    for (const auto& st : m_task.subtasks) {
        auto* row = new QWidget(m_subtaskListWidget);
        row->setObjectName(QStringLiteral("subtaskRow"));
        row->setAttribute(Qt::WA_StyledBackground, true);
        row->setMinimumHeight(32);
        row->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
        row->setStyleSheet(QStringLiteral("#subtaskRow { background: %1; border-radius: 8px; }").arg(m_palette.inputBg.name()));
        auto* rl = new QHBoxLayout(row);
        rl->setContentsMargins(9, 6, 7, 6);
        rl->setSpacing(8);

        auto* chk = new QPushButton(row);
        chk->setCursor(Qt::PointingHandCursor);
        chk->setFixedSize(18, 18);
        if (st.completed) {
            chk->setIcon(VectorIcons::icon(IconKind::Check, 11, Qt::white, 2.5));
            chk->setStyleSheet(QStringLiteral("QPushButton { background: %1; border: none; border-radius: 9px; }")
                               .arg(m_palette.success.name()));
        } else {
            chk->setStyleSheet(QStringLiteral(
                "QPushButton { background: transparent; border: 1.5px solid %1; border-radius: 9px; }"
                "QPushButton:hover { border-color: %2; }")
                .arg(m_palette.textMuted.name(), m_palette.accent.name()));
        }
        const int stId = st.id;
        const QString stTitle = st.title;
        const bool nextComp = !st.completed;
        connect(chk, &QPushButton::clicked, this, [this, stId, stTitle, nextComp]() {
            emit subtaskToggled(stId, stTitle, nextComp);
        });
        rl->addWidget(chk, 0, Qt::AlignVCenter);

        auto* lbl = new QLabel(st.title, row);
        lbl->setWordWrap(true);
        lbl->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
        lbl->setStyleSheet(QStringLiteral(
            "background: transparent; font-size: 12px; color: %1; text-decoration: %2;")
            .arg(st.completed ? m_palette.textMuted.name() : m_palette.textPrimary.name(),
                 st.completed ? QStringLiteral("line-through") : QStringLiteral("none")));
        rl->addWidget(lbl, 1);

        auto* del = new QPushButton(row);
        del->setCursor(Qt::PointingHandCursor);
        del->setFixedSize(20, 20);
        del->setIcon(VectorIcons::icon(IconKind::Close, 10, m_palette.textMuted, 1.8));
        del->setStyleSheet(QStringLiteral(
            "QPushButton { background: transparent; border: none; border-radius: 5px; }"
            "QPushButton:hover { background: %1; }").arg(m_palette.dangerSoft.name()));
        connect(del, &QPushButton::clicked, this, [this, stId]() {
            emit subtaskDeleted(stId);
        });
        rl->addWidget(del, 0, Qt::AlignVCenter);

        m_subtaskLayout->addWidget(row);
    }
    m_subtaskListWidget->updateGeometry();
}

void InspectorPanel::rebuildTags() {
    while (QLayoutItem* it = m_tagsGridLayout->takeAt(0)) {
        if (QWidget* w = it->widget()) {
            w->hide();
            w->setParent(nullptr);
            w->deleteLater();
        }
        delete it;
    }

    m_tagsContainer->setVisible(!m_task.tags.isEmpty());
    int col = 0;
    int row = 0;
    for (const QString& tag : m_task.tags) {
        auto* btn = new QPushButton(QStringLiteral("#%1  ×").arg(tag), m_tagsContainer);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(24);
        btn->setToolTip(QStringLiteral("点击移除标签 #%1").arg(tag));
        btn->setStyleSheet(QStringLiteral(
            "QPushButton { background: %1; color: %2; border: none; border-radius: 6px; "
            "font-size: 11px; font-weight: 500; padding: 0 8px; }"
            "QPushButton:hover { background: %3; color: %4; }")
            .arg(m_palette.tagBg.name(), m_palette.tagText.name(), m_palette.dangerSoft.name(), m_palette.danger.name()));
        connect(btn, &QPushButton::clicked, this, [this, tag]() {
            m_task.tags.removeAll(tag);
            rebuildTags();
            commitChanges();
        });
        m_tagsGridLayout->addWidget(btn, row, col);
        if (++col >= 3) {
            col = 0;
            ++row;
        }
    }
    m_tagsGridLayout->setColumnStretch(3, 1);
}

void InspectorPanel::showCalendarPicker() {
    QMenu menu(this);
    auto* act = new QWidgetAction(&menu);
    auto* cal = new QCalendarWidget(&menu);
    cal->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    cal->setGridVisible(false);
    cal->setSelectedDate(m_task.dueDate.isValid() ? m_task.dueDate : QDate::currentDate());
    cal->setFixedSize(268, 210);
    connect(cal, &QCalendarWidget::clicked, &menu, [this, &menu](const QDate& d) {
        m_task.dueDate = d;
        updateDueDateDisplay();
        commitChanges();
        menu.close();
    });
    act->setDefaultWidget(cal);
    menu.addAction(act);
    menu.exec(m_duePickBtn->mapToGlobal(QPoint(-140, m_duePickBtn->height() + 4)));
}

void InspectorPanel::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), m_palette.inspectorBg);
    p.setPen(QPen(m_palette.divider, 1));
    p.drawLine(0, 0, 0, height());
}

} // namespace lumina
