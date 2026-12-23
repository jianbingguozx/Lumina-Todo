# 拾光待办 · Lumina Todo

A sleek, lightweight, native Linux desktop to-do list, calendar, and Pomodoro focus planner built with C++17, Qt5, and SQLite.

一款美观、轻量、本地优先的 Linux 桌面待办事项与专注番茄钟软件，基于 C++17、Qt5 与 SQLite 原生构建。

## Features / 核心特性

- **Dual Themes / 双主题切换**：内置「晨雾白」浅色与「静谧夜」深色主题，支持 `Ctrl+Shift+D` 一键切换。
- **Smart Views & Custom Lists / 智能视图与自定义清单**：今日待办（含进度环与逾期分组）、收件箱、未来 7 天、重要星标、全部任务、已完成归档及彩色自定义清单。
- **Interactive Month Calendar / 交互式月历**：以彩色优先级圆点直观展示每日日程，点击日期即可查看或快速添加任务。
- **Built-in Pomodoro Focus / 专注番茄钟**：支持 25m 专注 / 5m 短休 / 15m 长休，支持绑定具体待办任务与侧栏实时倒计时条。
- **Full Task Management / 完整任务能力**：子任务清单、四级优先级、截止日期与定时提醒、每日/每周/每月重复任务、多标签筛选、误删撤销以及 JSON / Markdown 备份导出。
- **Native & Local-First / 原生轻量与本地隐私**：原生编译启动迅速，数据以 SQLite WAL 模式保存在本地 `~/.local/share/LuminaTodo/lumina_todo.db`。

## Build from Source / 从源码编译

### Dependencies (Ubuntu / Debian)

```bash
sudo apt install build-essential cmake qtbase5-dev libqt5sql5-sqlite
```

### Compile & Run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
./build/lumina-todo
```

## Keyboard Shortcuts / 快捷键

| Shortcut | Action |
| :--- | :--- |
| `Ctrl+N` | 聚焦快捷添加输入框 |
| `Ctrl+F` | 搜索任务、备注或标签 |
| `Ctrl+1` ~ `Ctrl+7` | 切换 今日 / 收件箱 / 即将到来 / 星标 / 全部 / 日历 / 番茄钟 |
| `Ctrl+I` | 展开 / 收起右侧任务详情面板 |
| `Ctrl+Shift+D` | 切换深色 / 浅色主题 |
| `Esc` | 清空搜索或关闭详情面板 |

## License

This project is licensed under the **MIT + NO CLAUDE License (MITNC-1.0)** (`LicenseRef-MITNC-1.0`). See the [LICENSE](LICENSE) file for details.
