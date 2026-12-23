#pragma once

#include <QColor>
#include <QString>
#include <QStringList>

namespace lumina {

enum class ThemeMode {
    Light = 0,
    Dark = 1
};

struct ThemePalette {
    ThemeMode mode = ThemeMode::Light;

    // Surfaces
    QColor windowBg;
    QColor sidebarBg;
    QColor sidebarBorder;
    QColor sidebarItemHover;
    QColor sidebarItemActive;
    QColor sidebarItemActiveText;

    QColor cardBg;
    QColor cardHoverBg;
    QColor cardSelectedBg;
    QColor cardBorder;
    QColor cardHoverBorder;
    QColor cardSelectedBorder;

    QColor inspectorBg;
    QColor inputBg;
    QColor inputBorder;
    QColor inputFocusBorder;
    QColor divider;

    // Typography
    QColor textPrimary;
    QColor textSecondary;
    QColor textMuted;
    QColor textInverse;

    // Accents & semantic
    QColor accent;
    QColor accentHover;
    QColor accentSoft;
    QColor accentText;

    QColor danger;
    QColor dangerSoft;
    QColor warning;
    QColor warningSoft;
    QColor success;
    QColor successSoft;
    QColor info;
    QColor infoSoft;

    QColor starColor;
    QColor badgeBg;
    QColor badgeText;
    QColor tagBg;
    QColor tagText;
    QColor pillBg;
    QColor pillHoverBg;
};

class Theme {
public:
    static ThemePalette light();
    static ThemePalette dark();
    static ThemePalette forMode(ThemeMode mode);
    static QString buildStyleSheet(const ThemePalette& p);
    static QStringList presetListColors();
};

} // namespace lumina
