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

# Support both Qt6 (macOS / Windows / modern Linux) and Qt5 (Ubuntu 22.04 / 24.04)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets Sql Test)
message(STATUS "Building LuminaTodo v${PROJECT_VERSION} with Qt ${QT_VERSION_MAJOR} (${Qt${QT_VERSION_MAJOR}_VERSION})")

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

set(PLATFORM_SOURCES "")
if(WIN32)
    list(APPEND PLATFORM_SOURCES resources/lumina-todo.rc)
elseif(APPLE)
    set(MACOS_ICON "${CMAKE_CURRENT_BINARY_DIR}/lumina-todo.icns")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/lumina-todo.icns")
        set(MACOS_ICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/lumina-todo.icns")
    endif()
    if(EXISTS "${MACOS_ICON}")
        set_source_files_properties("${MACOS_ICON}" PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
        list(APPEND PLATFORM_SOURCES "${MACOS_ICON}")
    endif()
endif()

add_executable(lumina-todo WIN32 MACOSX_BUNDLE
    src/main.cpp
    ${CORE_SOURCES}
    ${UI_SOURCES}
    ${PLATFORM_SOURCES}
)

if(APPLE)
    set_target_properties(lumina-todo PROPERTIES
        OUTPUT_NAME "Lumina Todo"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist.in"
    )
endif()

target_include_directories(lumina-todo PRIVATE src)
target_link_libraries(lumina-todo PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
)

if(MSVC)
    target_compile_options(lumina-todo PRIVATE /utf-8 /W3)
else()
    target_compile_options(lumina-todo PRIVATE -O2 -Wall -Wextra -Wno-unused-parameter)
endif()

# Unit test target for core database and logic
enable_testing()
add_executable(test_database
    src/tests/test_database.cpp
    ${CORE_SOURCES}
)
target_include_directories(test_database PRIVATE src)
target_link_libraries(test_database PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Sql
    Qt${QT_VERSION_MAJOR}::Test
)
if(MSVC)
    target_compile_options(test_database PRIVATE /utf-8 /W3)
endif()
add_test(NAME DatabaseTests COMMAND test_database)

# Install rules (used by `cmake --install` and CPack .deb packaging on Linux)
if(UNIX AND NOT APPLE)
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
    set(CPACK_PACKAGE_DESCRIPTION "Lumina Todo (拾光待办) is a native C++17/Qt desktop to-do list, interactive calendar, and Pomodoro focus timer backed by local SQLite storage.")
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
    if(QT_VERSION_MAJOR EQUAL 6)
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6sql6-sqlite")
    else()
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt5sql5-sqlite")
    endif()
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
