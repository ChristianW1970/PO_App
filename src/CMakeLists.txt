cmake_minimum_required(VERSION 3.21)

project(PO_App VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

qt_add_executable(PO_App
    main.cpp
    Developer.h Developer.cpp
    ProjectData.h ProjectData.cpp
    PeriodTable.h PeriodTable.cpp
    DeveloperDialog.h DeveloperDialog.cpp
    DeveloperListDialog.h DeveloperListDialog.cpp
    MainWindow.h MainWindow.cpp
)

# Start as GUI application without a console window.
set_target_properties(PO_App PROPERTIES WIN32_EXECUTABLE ON)

target_link_libraries(PO_App PRIVATE Qt6::Widgets)
