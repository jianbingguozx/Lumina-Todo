cmake_minimum_required(VERSION 3.16)

set(LUMINA_VERSION "1.0.0" CACHE STRING "Package version")
set(LUMINA_DISTRO_TAG "" CACHE STRING "Optional distro suffix for package filename, e.g. ubuntu22.04")

project(LuminaTodo VERSION ${LUMINA_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

include(GNUInstallDirs)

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

# Install rules (used by `cmake --install` and CPack .deb packaging)
set(CMAKE_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS
    OWNER_READ OWNER_WRITE OWNER_EXECUTE
    GROUP_READ GROUP_EXECUTE
    WORLD_READ WORLD_EXECUTE
)

install(TARGETS lumina-todo
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES resources/lumina-todo.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
)
install(FILES resources/lumina-todo.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
install(FILES LICENSE README.md
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/lumina-todo
)

# CPack configuration for Ubuntu/Debian (.deb) and portable archives (.tar.gz)
if(UNIX AND NOT APPLE)
    find_program(DPKG_CMD dpkg)
    if(DPKG_CMD)
        execute_process(
            COMMAND ${DPKG_CMD} --print-architecture
            OUTPUT_VARIABLE DEB_ARCH
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
    else()
        set(DEB_ARCH "${CMAKE_SYSTEM_PROCESSOR}")
    endif()

    set(CPACK_PACKAGE_NAME "lumina-todo")
    set(CPACK_PACKAGE_VENDOR "Lumina Todo")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A sleek, lightweight native Linux desktop to-do list, calendar, and Pomodoro planner")
    set(CPACK_PACKAGE_DESCRIPTION "Lumina Todo (拾光待办) is a native C++17/Qt5 desktop to-do list, interactive calendar, and Pomodoro focus timer backed by local SQLite storage.")
    set(CPACK_PACKAGE_CONTACT "jianbingguozx <jianbingguozx@users.noreply.github.com>")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
    set(CPACK_STRIP_FILES TRUE)
    set(CPACK_GENERATOR "DEB;TGZ")

    set(CPACK_DEBIAN_PACKAGE_NAME "lumina-todo")
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "${DEB_ARCH}")
    set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://github.com/jianbingguozx/Lumina-Todo")
    set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    # Qt SQLite driver is loaded dynamically as a plugin at runtime
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt5sql5-sqlite")
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "fonts-noto-cjk, libnotify-bin")

    if(LUMINA_DISTRO_TAG)
        set(CPACK_DEBIAN_FILE_NAME "lumina-todo_${PROJECT_VERSION}_${LUMINA_DISTRO_TAG}_${DEB_ARCH}.deb")
        set(CPACK_PACKAGE_FILE_NAME "lumina-todo_${PROJECT_VERSION}_${LUMINA_DISTRO_TAG}_${DEB_ARCH}")
    else()
        set(CPACK_DEBIAN_FILE_NAME "lumina-todo_${PROJECT_VERSION}_${DEB_ARCH}.deb")
        set(CPACK_PACKAGE_FILE_NAME "lumina-todo_${PROJECT_VERSION}_${DEB_ARCH}")
    endif()

    include(CPack)
endif()
