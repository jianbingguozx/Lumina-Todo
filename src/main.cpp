#include "core/Database.h"
#include "ui/MainWindow.h"
#include "ui/VectorIcons.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFont>
#include <QPixmap>
#include <QStandardPaths>
#include <QTimer>

int main(int argc, char* argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("LuminaTodo"));
    app.setApplicationDisplayName(QStringLiteral("拾光待办"));
    app.setOrganizationName(QStringLiteral("Lumina"));
    app.setWindowIcon(lumina::VectorIcons::appIcon());

#if defined(Q_OS_MACOS)
    QFont defaultFont(QStringLiteral("PingFang SC"));
#elif defined(Q_OS_WIN)
    QFont defaultFont(QStringLiteral("Microsoft YaHei UI"));
#else
    QFont defaultFont(QStringLiteral("Noto Sans CJK SC"));
#endif
    defaultFont.setPixelSize(13);
    defaultFont.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(defaultFont);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("拾光待办 · 美观实用的本地桌面待办事项软件"));
    parser.addHelpOption();
    QCommandLineOption dbOpt(QStringLiteral("db"), QStringLiteral("指定自定义 SQLite 数据库路径"), QStringLiteral("path"));
    QCommandLineOption shotOpt(QStringLiteral("screenshot-dir"), QStringLiteral("渲染预览截图到指定目录并退出"), QStringLiteral("dir"));
    parser.addOption(dbOpt);
    parser.addOption(shotOpt);
    parser.process(app);

    QString dbPath = parser.value(dbOpt);
    if (dbPath.isEmpty()) {
        const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dataDir);
        dbPath = dataDir + QStringLiteral("/lumina_todo.db");
    }

    lumina::Database db;
    if (!db.init(dbPath, true)) {
        return 1;
    }

    lumina::MainWindow win(&db);
    win.show();

    const QString shotDir = parser.value(shotOpt);
    if (!shotDir.isEmpty()) {
        QDir().mkpath(shotDir);
        QTimer::singleShot(150, [&win, &app, shotDir]() {
            win.resize(1240, 780);
            win.setThemeMode(lumina::ThemeMode::Light, false);
            win.switchView(lumina::SmartView::Today, 0);
            app.processEvents();
            win.grab().save(shotDir + QStringLiteral("/01_today_light.png"));

            win.setThemeMode(lumina::ThemeMode::Dark, false);
            app.processEvents();
            win.grab().save(shotDir + QStringLiteral("/02_today_dark.png"));

            win.setThemeMode(lumina::ThemeMode::Light, false);
            win.switchView(lumina::SmartView::Calendar, 0);
            app.processEvents();
            win.grab().save(shotDir + QStringLiteral("/03_calendar_light.png"));

            win.switchView(lumina::SmartView::Focus, 0);
            win.setInspectorOpen(false);
            app.processEvents();
            win.grab().save(shotDir + QStringLiteral("/04_focus_light.png"));

            win.setThemeMode(lumina::ThemeMode::Dark, false);
            app.processEvents();
            win.grab().save(shotDir + QStringLiteral("/05_focus_dark.png"));

            app.quit();
        });
    }

    return app.exec();
}
