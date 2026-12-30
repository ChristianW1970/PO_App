cmake_minimum_required(VERSION 3.21)

project(PO_App VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test)
qt_standard_project_setup()

# Data model and JSON files, independent of the user interface.
qt_add_library(po_model STATIC
    model/Developer.h model/Developer.cpp
    model/Planning.h model/Planning.cpp
    model/ProjectData.h model/ProjectData.cpp
)
target_include_directories(po_model PUBLIC model)
target_link_libraries(po_model PUBLIC Qt6::Core)

# Windows and dialogs.
qt_add_library(po_ui STATIC
    ui/DeveloperDialog.h ui/DeveloperDialog.cpp
    ui/EditDialog.h ui/EditDialog.cpp
    ui/EpicDialog.h ui/EpicDialog.cpp
    ui/ListDialog.h ui/ListDialog.cpp
    ui/ListSpecs.h ui/ListSpecs.cpp
    ui/MainWindow.h ui/MainWindow.cpp
    ui/PeriodTable.h ui/PeriodTable.cpp
    ui/ReleaseDialog.h ui/ReleaseDialog.cpp
    ui/SkillDialog.h ui/SkillDialog.cpp
    ui/SprintDialog.h ui/SprintDialog.cpp
    ui/StoryDialog.h ui/StoryDialog.cpp
    ui/StoryStatusDialog.h ui/StoryStatusDialog.cpp
    ui/TableCell.h ui/TableCell.cpp
    ui/Widgets.h ui/Widgets.cpp
)
target_include_directories(po_ui PUBLIC ui)
target_link_libraries(po_ui PUBLIC po_model Qt6::Widgets)

qt_add_executable(PO_App main.cpp)
# Start as GUI application without a console window.
set_target_properties(PO_App PROPERTIES WIN32_EXECUTABLE ON)
target_link_libraries(PO_App PRIVATE po_ui)

enable_testing()
qt_add_executable(po_tests tests/tst_po_app.cpp)
target_link_libraries(po_tests PRIVATE po_ui Qt6::Test)
add_test(NAME po_tests COMMAND po_tests)
# No windows on the screen while testing.
set_tests_properties(po_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
