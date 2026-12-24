<div align="center">

<img src="resources/lumina-todo.svg" width="88" height="88" alt="Lumina Todo Logo" />

# 拾光待办 · Lumina Todo

**一款美观、轻量、本地优先的 Linux 桌面待办事项、月历与专注番茄钟软件**

A sleek, lightweight, local-first native Linux desktop to-do list, calendar, and Pomodoro focus planner built with **C++17**, **Qt5**, and **SQLite**.

[![Language](https://img.shields.io/badge/C%2B%2B-17-3B82F6?style=flat-square)](https://isocpp.org/)
[![Framework](https://img.shields.io/badge/Qt-5-41CD52?style=flat-square)](https://www.qt.io/)
[![Database](https://img.shields.io/badge/SQLite-WAL-003B57?style=flat-square)](https://www.sqlite.org/)
[![License](https://img.shields.io/badge/License-MITNC--1.0-6366F1?style=flat-square)](LICENSE)

</div>

---

## 界面预览 / Screenshots

### 1. 主界面：双主题无缝切换（晨雾白 & 静谧夜）

三栏式工作台布局：**左侧智能视图与自定义清单导航** + **中央卡片式待办流与快捷添加栏** + **右侧可折叠任务详情抽屉**。支持 `Ctrl+Shift+D` 或点击左下角按钮瞬时切换浅色/深色主题，全部图标与进度环均由 `QPainter` 抗锯齿矢量绘制。

**晨雾白（Light Theme）**

![拾光待办 浅色主题主界面](docs/screenshots/today-light.png)

**静谧夜（Dark Theme）**

![拾光待办 深色主题主界面](docs/screenshots/today-dark.png)

---

### 2. 交互式月历视图（Calendar View）

月历单元格下方自动以彩色圆点预览当日任务的优先级与完成状态（红=高优、橙=中优、蓝=普通、绿=已完成）。点击任意日期即可查看当日日程，并在下方输入框中直接为该日期快速添加待办。

![拾光待办 日历视图](docs/screenshots/calendar-light.png)

---

### 3. 专注番茄钟（Pomodoro Focus）

内置极简沉浸式番茄计时器，支持 **专注 25m / 短休 5m / 长休 15m** 模式切换，可直接绑定任意待办任务；切换回任务列表时侧栏底部会自动显示实时倒计时条，完成专注后自动累加该任务的专注次数并推送桌面通知。

| 晨雾白 · 专注页 | 静谧夜 · 专注页 |
| :---: | :---: |
| ![专注番茄钟 浅色](docs/screenshots/focus-light.png) | ![专注番茄钟 深色](docs/screenshots/focus-dark.png) |

---

## 核心特性 / Features

- **多维度智能视图**：`今日待办`（自动区分「已逾期 / 今日计划 / 今日已完成」并附带今日进度环）、`收件箱`、`即将到来（未来 7 天）`、`重要星标`、`全部任务`、`日历视图`、`专注番茄`、`已完成归档`。
- **彩色自定义清单**：自由创建、编辑、重命名与删除自定义清单，内置 8 种精选主题标识色。
- **高效快捷录入**：顶部快捷添加栏回车即存，内联支持一键指定截止日期、四级优先级、所属清单与重要星标。
- **完整任务详情抽屉**：支持多行备注、可勾选的**子任务清单**（卡片同步展示 `2/3` 进度）、`HH:mm` 桌面通知提醒、**每天 / 每周 / 每月重复规则**（勾选完成后自动生成下一次重复任务并重置子任务）以及多标签管理。
- **实用细节打磨**：实时关键词搜索、按标签筛选、多维度排序、右键快捷菜单、**删除 5 秒撤销提示条**、系统托盘图标以及 **JSON 备份导入导出 / Markdown 清单导出**。
- **原生极速 & 隐私优先**：纯 C++17 / Qt5 原生编译，无 Electron 内存开销；所有数据均以 SQLite（WAL 模式）保存在本地，完全离线可用。

---

## 本地数据存储 / Local Data Storage

日常编辑的待办、清单与偏好设置默认保存在系统用户数据目录：

```text
~/.local/share/Lumina/LuminaTodo/lumina_todo.db
```

- 也可以通过命令行参数 `--db /path/to/custom.db` 指定自定义数据库路径。
- 随时可通过侧栏左下角的导出按钮一键导出 **JSON 完整备份** 或 **Markdown 清单**。

---

## 安装方式 / Installation

### 方式一：下载 `.deb` 安装包（推荐 · Ubuntu x86_64 & ARM64）

前往 [Releases](https://github.com/jianbingguozx/Lumina-Todo/releases) 页面，根据你的 Ubuntu 版本和 CPU 架构（可运行 `lsb_release -rs && dpkg --print-architecture` 查看）下载对应的 `.deb` 安装包：

- **Ubuntu 22.04 LTS**：`lumina-todo_<version>_ubuntu22.04_amd64.deb`（x86_64） / `arm64.deb`（ARM64）
- **Ubuntu 24.04 LTS**：`lumina-todo_<version>_ubuntu24.04_amd64.deb`（x86_64） / `arm64.deb`（ARM64）

执行一键安装（自动安装 Qt5 / SQLite 依赖并注册桌面应用图标）：

```bash
sudo apt update
sudo apt install ./lumina-todo_*.deb
```

安装后即可在系统应用启动器中搜索 **「拾光待办」** 或在终端输入 `lumina-todo` 启动。如需卸载：

```bash
sudo apt remove lumina-todo
```

---

### 方式二：从源码编译与本地打包（Ubuntu / Debian）

#### 1. 安装编译依赖

```bash
sudo apt update
sudo apt install build-essential cmake dpkg-dev qtbase5-dev libqt5sql5-sqlite
```

#### 2. 编译、测试与运行

```bash
git clone https://github.com/jianbingguozx/Lumina-Todo.git
cd Lumina-Todo

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build -j$(nproc)

# 运行核心数据库单元测试
ctest --test-dir build --output-on-failure

# 直接启动拾光待办
./build/lumina-todo

# （可选）在本地打包为 .deb 安装包
cd build && cpack -G DEB
```

---

## 常用快捷键 / Keyboard Shortcuts

| 快捷键 | 功能说明 |
| :--- | :--- |
| `Ctrl+N` | 聚焦顶部快捷添加输入框 |
| `Ctrl+F` | 聚焦侧栏搜索框（支持搜索标题、备注与标签） |
| `Ctrl+1` ~ `Ctrl+7` | 快速切换 今日 / 收件箱 / 即将到来 / 星标 / 全部 / 日历 / 番茄钟 |
| `Ctrl+I` | 展开 / 收起右侧任务详情面板 |
| `Ctrl+Shift+D` | 切换深色 / 浅色主题 |
| `Esc` | 清空搜索或关闭右侧详情面板 |

---

## 项目结构 / Project Structure

```text
Lumina-Todo/
├── .github/workflows/
│   ├── ci.yml                  # Ubuntu 22.04/24.04 × x86_64/ARM64 自动构建测试
│   └── release.yml             # 推送 v* Tag 自动打包双架构 .deb 并发布 Release
├── CMakeLists.txt              # 构建、安装与 CPack .deb 打包配置
├── LICENSE                     # MIT + NO CLAUDE License (MITNC-1.0)
├── README.md
├── docs/screenshots/           # 应用界面预览截图
├── resources/
│   ├── lumina-todo.desktop     # Linux 桌面启动器配置
│   └── lumina-todo.svg         # 应用矢量图标
└── src/
    ├── main.cpp                # 程序入口、字体与命令行参数
    ├── core/
    │   ├── Models.h            # 任务、子任务、清单与视图数据模型
    │   └── Database.{h,cpp}    # SQLite WAL 持久化、重复任务与导入导出
    ├── ui/
    │   ├── Theme.{h,cpp}       # 晨雾白 / 静谧夜双主题与 QSS 样式
    │   ├── VectorIcons.{h,cpp} # QPainter 抗锯齿矢量图标引擎
    │   ├── ProgressRing.{h,cpp}# 圆形进度环（今日进度 & 番茄钟）
    │   ├── SidebarWidget.*     # 左侧导航、搜索与自定义清单管理
    │   ├── QuickAddBar.*       # 顶部快捷录入卡片
    │   ├── TaskItemWidget.*    # 自绘任务卡片
    │   ├── InspectorPanel.*    # 右侧任务详情、子任务与排期抽屉
    │   ├── CalendarView.*      # 交互式月历视图
    │   ├── FocusWidget.*       # 沉浸式专注番茄钟视图
    │   ├── ToastBanner.*       # 浮动提示与误删撤销横幅
    │   └── MainWindow.*        # 主窗口、托盘、快捷键与提醒调度
    └── tests/
        └── test_database.cpp   # 数据库 CRUD / 重复任务 / 导入导出单测
```

---

## License

This project is licensed under the **MIT + NO CLAUDE License (MITNC-1.0)** (`LicenseRef-MITNC-1.0`). See the [LICENSE](LICENSE) file for full details.
