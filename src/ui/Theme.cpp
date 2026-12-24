#include "Theme.h"

namespace lumina {

ThemePalette Theme::light() {
    ThemePalette p;
    p.mode = ThemeMode::Light;

    // Warm Porcelain / Nordic Mist Light
    p.windowBg               = QColor("#F8F9FB");
    p.sidebarBg              = QColor("#F2F4F8");
    p.sidebarBorder          = QColor("#E5E8EF");
    p.sidebarItemHover       = QColor("#E8ECF3");
    p.sidebarItemActive      = QColor("#E2ECFF");
    p.sidebarItemActiveText  = QColor("#1D4ED8");

    p.cardBg                 = QColor("#FFFFFF");
    p.cardHoverBg            = QColor("#FDFEFF");
    p.cardSelectedBg         = QColor("#F3F7FF");
    p.cardBorder             = QColor("#EAEDF3");
    p.cardHoverBorder        = QColor("#D2DDF2");
    p.cardSelectedBorder     = QColor("#3B82F6");

    p.inspectorBg            = QColor("#FFFFFF");
    p.inputBg                = QColor("#F5F7FA");
    p.inputBorder            = QColor("#E2E6EE");
    p.inputFocusBorder       = QColor("#3B82F6");
    p.divider                = QColor("#E8ECF2");

    p.textPrimary            = QColor("#111827");
    p.textSecondary          = QColor("#4B5563");
    p.textMuted              = QColor("#9CA3AF");
    p.textInverse            = QColor("#FFFFFF");

    p.accent                 = QColor("#3B82F6");
    p.accentHover            = QColor("#2563EB");
    p.accentSoft             = QColor("#EFF6FF");
    p.accentText             = QColor("#1D4ED8");

    p.danger                 = QColor("#EF4444");
    p.dangerSoft             = QColor("#FEF2F2");
    p.warning                = QColor("#F59E0B");
    p.warningSoft            = QColor("#FFFBEB");
    p.success                = QColor("#10B981");
    p.successSoft            = QColor("#ECFDF5");
    p.info                   = QColor("#6366F1");
    p.infoSoft               = QColor("#EEF2FF");

    p.starColor              = QColor("#F59E0B");
    p.badgeBg                = QColor("#E5E9F0");
    p.badgeText              = QColor("#4B5563");
    p.tagBg                  = QColor("#F1F5F9");
    p.tagText                = QColor("#475569");
    p.pillBg                 = QColor("#F1F4F9");
    p.pillHoverBg            = QColor("#E4EAF3");
    return p;
}

ThemePalette Theme::dark() {
    ThemePalette p;
    p.mode = ThemeMode::Dark;

    // Midnight Slate Dark
    p.windowBg               = QColor("#0F1219");
    p.sidebarBg              = QColor("#151923");
    p.sidebarBorder          = QColor("#232938");
    p.sidebarItemHover       = QColor("#1E2433");
    p.sidebarItemActive      = QColor("#1D2B49");
    p.sidebarItemActiveText  = QColor("#93C5FD");

    p.cardBg                 = QColor("#181D29");
    p.cardHoverBg            = QColor("#1D2332");
    p.cardSelectedBg         = QColor("#1A263D");
    p.cardBorder             = QColor("#252C3D");
    p.cardHoverBorder        = QColor("#35415C");
    p.cardSelectedBorder     = QColor("#60A5FA");

    p.inspectorBg            = QColor("#151923");
    p.inputBg                = QColor("#1D2332");
    p.inputBorder            = QColor("#2B3347");
    p.inputFocusBorder       = QColor("#60A5FA");
    p.divider                = QColor("#232938");

    p.textPrimary            = QColor("#F1F5F9");
    p.textSecondary          = QColor("#94A3B8");
    p.textMuted              = QColor("#64748B");
    p.textInverse            = QColor("#0F172A");

    p.accent                 = QColor("#3B82F6");
    p.accentHover            = QColor("#60A5FA");
    p.accentSoft             = QColor("#1B2B4B");
    p.accentText             = QColor("#93C5FD");

    p.danger                 = QColor("#F87171");
    p.dangerSoft             = QColor("#361B22");
    p.warning                = QColor("#FBBF24");
    p.warningSoft            = QColor("#352815");
    p.success                = QColor("#34D399");
    p.successSoft            = QColor("#133329");
    p.info                   = QColor("#818CF8");
    p.infoSoft               = QColor("#202446");

    p.starColor              = QColor("#FBBF24");
    p.badgeBg                = QColor("#252C3D");
    p.badgeText              = QColor("#94A3B8");
    p.tagBg                  = QColor("#22293A");
    p.tagText                = QColor("#CBD5E1");
    p.pillBg                 = QColor("#1F2636");
    p.pillHoverBg            = QColor("#2A3347");
    return p;
}

ThemePalette Theme::forMode(ThemeMode mode) {
    return mode == ThemeMode::Dark ? dark() : light();
}

QStringList Theme::presetListColors() {
    return {
        QStringLiteral("#3B82F6"), // Ocean Blue
        QStringLiteral("#4F46E5"), // Indigo
        QStringLiteral("#8B5CF6"), // Violet
        QStringLiteral("#EC4899"), // Rose
        QStringLiteral("#EF4444"), // Coral
        QStringLiteral("#F59E0B"), // Amber
        QStringLiteral("#10B981"), // Emerald
        QStringLiteral("#0D9488")  // Teal
    };
}

QString Theme::buildStyleSheet(const ThemePalette& p) {
    const QString scrollThumb = p.mode == ThemeMode::Dark ? QStringLiteral("#2F384D") : QStringLiteral("#D1D7E2");
    const QString scrollThumbHover = p.mode == ThemeMode::Dark ? QStringLiteral("#455270") : QStringLiteral("#AEB8C9");

#if defined(Q_OS_MACOS)
    const QString fontStack = QStringLiteral("\"PingFang SC\", \".AppleSystemUIFont\", \"Helvetica Neue\", sans-serif");
#elif defined(Q_OS_WIN)
    const QString fontStack = QStringLiteral("\"Microsoft YaHei UI\", \"Segoe UI\", sans-serif");
#else
    const QString fontStack = QStringLiteral("\"Noto Sans CJK SC\", \"DejaVu Sans\", sans-serif");
#endif

    QString qss = QStringLiteral(R"(
        * {
            font-family: %15;
            outline: none;
        }
        QMainWindow, QDialog {
            background-color: %1;
            color: %2;
        }
        QWidget {
            color: %2;
        }
        QScrollArea {
            background: transparent;
            border: none;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 7px;
            margin: 4px 1px 4px 1px;
        }
        QScrollBar::handle:vertical {
            background: %3;
            min-height: 36px;
            border-radius: 3px;
        }
        QScrollBar::handle:vertical:hover {
            background: %4;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: transparent;
            height: 0px;
        }
        QScrollBar:horizontal {
            background: transparent;
            height: 7px;
            margin: 1px 4px 1px 4px;
        }
        QScrollBar::handle:horizontal {
            background: %3;
            min-width: 36px;
            border-radius: 3px;
        }
        QScrollBar::handle:horizontal:hover {
            background: %4;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
        QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
            background: transparent;
            width: 0px;
        }
        QToolTip {
            background-color: %5;
            color: %2;
            border: 1px solid %6;
            border-radius: 7px;
            padding: 5px 9px;
            font-size: 12px;
        }
        QMenu {
            background-color: %5;
            color: %2;
            border: 1px solid %6;
            border-radius: 10px;
            padding: 5px;
        }
        QMenu::item {
            padding: 7px 14px;
            border-radius: 6px;
            font-size: 13px;
        }
        QMenu::item:selected {
            background-color: %7;
            color: %8;
        }
        QMenu::separator {
            height: 1px;
            background: %6;
            margin: 5px 8px;
        }
        QLineEdit, QPlainTextEdit, QComboBox, QTimeEdit {
            background-color: %9;
            color: %2;
            border: 1px solid %10;
            border-radius: 9px;
            padding: 6px 10px;
            font-size: 13px;
            selection-background-color: %11;
            selection-color: #FFFFFF;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QTimeEdit:focus {
            border: 1px solid %11;
        }
        QComboBox::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: center right;
            border: none;
            width: 24px;
        }
        QComboBox::down-arrow {
            image: none;
            width: 0px;
            height: 0px;
        }
        QComboBox QAbstractItemView {
            background-color: %5;
            color: %2;
            border: 1px solid %6;
            border-radius: 8px;
            selection-background-color: %7;
            selection-color: %8;
            padding: 4px;
        }
        QCalendarWidget QWidget {
            alternate-background-color: %9;
            background-color: %5;
            color: %2;
        }
        QCalendarWidget QAbstractItemView:enabled {
            color: %2;
            background-color: %5;
            selection-background-color: %11;
            selection-color: #FFFFFF;
            border: none;
            font-size: 12px;
        }
        QCalendarWidget QAbstractItemView:disabled {
            color: %12;
        }
        QCalendarWidget QToolButton {
            color: %2;
            background: transparent;
            border: none;
            border-radius: 6px;
            padding: 4px 8px;
            font-weight: 600;
        }
        QCalendarWidget QToolButton:hover {
            background-color: %7;
        }
        QCalendarWidget QSpinBox {
            background: %9;
            color: %2;
            border: 1px solid %10;
            border-radius: 6px;
        }
        QMessageBox {
            background-color: %5;
            color: %2;
        }
        QMessageBox QPushButton {
            background-color: %13;
            color: %2;
            border: 1px solid %6;
            border-radius: 8px;
            padding: 6px 16px;
            min-width: 68px;
            font-size: 13px;
        }
        QMessageBox QPushButton:hover {
            background-color: %14;
        }
    )")
        .arg(p.windowBg.name())            // %1
        .arg(p.textPrimary.name())         // %2
        .arg(scrollThumb)                  // %3
        .arg(scrollThumbHover)             // %4
        .arg(p.cardBg.name())              // %5
        .arg(p.cardBorder.name())          // %6
        .arg(p.sidebarItemActive.name())   // %7
        .arg(p.sidebarItemActiveText.name()) // %8
        .arg(p.inputBg.name())             // %9
        .arg(p.inputBorder.name())         // %10
        .arg(p.accent.name())              // %11
        .arg(p.textMuted.name())           // %12
        .arg(p.pillBg.name())              // %13
        .arg(p.pillHoverBg.name())         // %14
        .arg(fontStack);                   // %15

    return qss;
}

} // namespace lumina
