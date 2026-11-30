cmake_minimum_required(VERSION 3.16)

project(OneSpace VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

find_package(Qt5 5.12 REQUIRED COMPONENTS Widgets)

add_executable(OneSpace
    src/main.cpp
    src/ApplicationController.cpp
    src/ApplicationController.h
    src/models/AppData.h
    src/models/Event.h
    src/models/Habit.h
    src/models/Task.h
    src/models/Transaction.h
    src/services/EventManager.cpp
    src/services/EventManager.h
    src/services/FinanceManager.cpp
    src/services/FinanceManager.h
    src/services/HabitManager.cpp
    src/services/HabitManager.h
    src/services/TaskManager.cpp
    src/services/TaskManager.h
    src/services/DataStorage.cpp
    src/services/DataStorage.h
    src/services/CommandParser.cpp
    src/services/CommandParser.h
    src/ui/CalendarPage.cpp
    src/ui/CalendarPage.h
    src/ui/PlannerCalendarWidget.cpp
    src/ui/PlannerCalendarWidget.h
    src/ui/DashboardPage.cpp
    src/ui/DashboardPage.h
    src/ui/ProductivityChartWidget.cpp
    src/ui/ProductivityChartWidget.h
    src/ui/FinancePage.cpp
    src/ui/FinancePage.h
    src/ui/HabitsPage.cpp
    src/ui/HabitsPage.h
    src/ui/HabitGridWidget.cpp
    src/ui/HabitGridWidget.h
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    src/ui/TasksPage.cpp
    src/ui/TasksPage.h
)

target_include_directories(OneSpace PRIVATE src)
target_link_libraries(OneSpace PRIVATE Qt5::Widgets)

if(MSVC)
    target_compile_options(OneSpace PRIVATE /W4)
else()
    target_compile_options(OneSpace PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(APPLE)
    set_target_properties(OneSpace PROPERTIES MACOSX_BUNDLE TRUE)
endif()

if(WIN32)
    set_target_properties(OneSpace PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Qt5 5.12 REQUIRED COMPONENTS Test)
    add_executable(OneSpaceTests
        tests/CoreTests.cpp
        src/services/TaskManager.cpp
        src/services/TaskManager.h
        src/services/EventManager.cpp
        src/services/EventManager.h
        src/services/HabitManager.cpp
        src/services/HabitManager.h
        src/services/FinanceManager.cpp
        src/services/FinanceManager.h
        src/services/DataStorage.cpp
        src/services/DataStorage.h
        src/services/CommandParser.cpp
        src/services/CommandParser.h
    )
    target_include_directories(OneSpaceTests PRIVATE src)
    target_link_libraries(OneSpaceTests PRIVATE Qt5::Test)
    add_test(NAME OneSpaceCoreTests COMMAND OneSpaceTests)
endif()
