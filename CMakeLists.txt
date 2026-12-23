cmake_minimum_required(VERSION 3.16)
project(LuminaTodo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Sql Test)

set(CORE_SOURCES
    src/core/Models.h
    src/core/Database.h
    src/core/Database.cpp
)

set(UI_SOURCES
    src/ui/Theme.h
    src/ui/Theme.cpp
    src/ui/VectorIcons.h
    src/ui/VectorIcons.cpp
    src/ui/ProgressRing.h
    src/ui/ProgressRing.cpp
    src/ui/ToastBanner.h
    src/ui/ToastBanner.cpp
    src/ui/SidebarWidget.h
    src/ui/SidebarWidget.cpp
    src/ui/QuickAddBar.h
    src/ui/QuickAddBar.cpp
    src/ui/TaskItemWidget.h
    src/ui/TaskItemWidget.cpp
    src/ui/InspectorPanel.h
    src/ui/InspectorPanel.cpp
    src/ui/CalendarView.h
    src/ui/CalendarView.cpp
    src/ui/FocusWidget.h
    src/ui/FocusWidget.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
)

add_executable(lumina-todo
    src/main.cpp
    ${CORE_SOURCES}
    ${UI_SOURCES}
)

target_include_directories(lumina-todo PRIVATE src)
target_link_libraries(lumina-todo PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Sql
)

target_compile_options(lumina-todo PRIVATE -O2 -Wall -Wextra -Wno-unused-parameter)

# Unit test target for core database and logic
enable_testing()
add_executable(test_database
    src/tests/test_database.cpp
    ${CORE_SOURCES}
)
target_include_directories(test_database PRIVATE src)
target_link_libraries(test_database PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Sql
    Qt5::Test
)
add_test(NAME DatabaseTests COMMAND test_database)
