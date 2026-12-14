cmake_minimum_required(VERSION 3.21)
project(CryptoMathEducator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Qt6 6.6 REQUIRED COMPONENTS Core Widgets Sql)

add_library(cryptomath_core STATIC
    src/cryptomath.cpp
    include/cryptomath.h
)
target_include_directories(cryptomath_core PUBLIC include)
target_compile_features(cryptomath_core PUBLIC cxx_std_17)

add_executable(CryptoMathEducator
    src/main.cpp
    src/database.cpp
    src/authservice.cpp
    src/authdialog.cpp
    src/taskrepository.cpp
    src/exportservice.cpp
    src/theme.cpp
    src/taskdialog.cpp
    src/mainwindow.cpp
    src/pages/dashboardpage.cpp
    src/pages/taskspage.cpp
    src/pages/practicepage.cpp
    src/pages/theorypage.cpp
    include/database.h
    include/authservice.h
    include/authdialog.h
    include/task.h
    include/taskrepository.h
    include/exportservice.h
    include/theme.h
    include/taskdialog.h
    include/mainwindow.h
    include/pages/dashboardpage.h
    include/pages/pageids.h
    include/pages/taskspage.h
    include/pages/practicepage.h
    include/pages/theorypage.h
    resources/resources.qrc
)
target_include_directories(CryptoMathEducator PRIVATE include)
target_link_libraries(CryptoMathEducator PRIVATE
    cryptomath_core
    Qt6::Core
    Qt6::Widgets
    Qt6::Sql
)

include(CTest)
if(BUILD_TESTING)
    add_executable(cryptomath_tests tests/test_cryptomath.cpp)
    target_link_libraries(cryptomath_tests PRIVATE cryptomath_core)
    add_test(NAME cryptomath_core_tests COMMAND cryptomath_tests)
endif()
