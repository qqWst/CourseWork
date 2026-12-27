cmake_minimum_required(VERSION 3.21)
project(CryptoMathEducator VERSION 2.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
# AUTORCC превращает XML из resources/resources.qrc (HTML-лекции и SQL-запросы)
# в вшитые в исполняемый файл ресурсы, которые C++ открывает как ":/lectures/...".
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(Qt6 6.6 REQUIRED COMPONENTS Core Widgets Sql)
find_package(Qt6 6.6 QUIET COMPONENTS Pdf)

add_library(CryptoMathCore STATIC
    src/cryptomath.cpp
    src/exercise.cpp
    src/exercisesupport.cpp
    include/cryptomath.h
    include/exercise.h
    include/exercisesupport.h
)
target_include_directories(CryptoMathCore PUBLIC include)
target_compile_features(CryptoMathCore PUBLIC cxx_std_17)

add_executable(CryptoMathEducator
    src/main.cpp
    src/database.cpp
    src/connectionsettings.cpp
    src/connectiondialog.cpp
    src/authservice.cpp
    src/authdialog.cpp
    src/lessonrepository.cpp
    src/assessmentrepository.cpp
    src/testbuilderdialog.cpp
    src/theme.cpp
    src/mainwindow.cpp
    src/pages/dashboardpage.cpp
    src/pages/practicepage.cpp
    src/pages/theorypage.cpp
    src/pages/assessmentpage.cpp
    src/lessoneditordialog.cpp
    src/sqlqueryloader.cpp
    include/database.h
    include/connectionsettings.h
    include/connectiondialog.h
    include/user.h
    include/authservice.h
    include/authdialog.h
    include/lessonrepository.h
    include/assessmentrepository.h
    include/testbuilderdialog.h
    include/variantselector.h
    include/theme.h
    include/mainwindow.h
    include/pages/dashboardpage.h
    include/pages/pageids.h
    include/pages/practicepage.h
    include/pages/theorypage.h
    include/pages/assessmentpage.h
    include/sqlqueryloader.h
    include/lessoneditordialog.h
    resources/resources.qrc
)
target_include_directories(CryptoMathEducator PRIVATE include)
target_link_libraries(CryptoMathEducator PRIVATE
    CryptoMathCore
    Qt6::Core
    Qt6::Widgets
    Qt6::Sql
)

# Импорт лекций из PDF: полный путь через Qt PDF, если модуль установлен.
if(TARGET Qt6::Pdf)
    target_link_libraries(CryptoMathEducator PRIVATE Qt6::Pdf)
    target_compile_definitions(CryptoMathEducator PRIVATE CRYPTOMATH_HAS_PDF=1)
    message(STATUS "Qt PDF найден — импорт лекций из PDF работает через QPdfDocument.")
else()
    message(WARNING
        "Qt PDF не найден: импорт лекций из PDF будет работать только через утилиту "
        "pdftotext (пакет poppler-utils).\n"
        "Как включить Qt PDF: Linux - установить пакет qt6-pdf-dev; "
        "Qt Online Installer - MaintenanceTool -> Add or remove components -> "
        "<версия Qt> -> Additional Libraries -> Qt PDF.\n"
        "После установки удалите CMakeCache.txt (или каталог сборки), иначе CMake "
        "запомнит, что модуль не найден.")
endif()

install(TARGETS CryptoMathEducator RUNTIME DESTINATION bin)

include(CTest)
if(BUILD_TESTING)
    add_executable(CryptoMathTests tests/test_cryptomath.cpp)
    target_link_libraries(CryptoMathTests PRIVATE CryptoMathCore)
    add_test(NAME CryptoMathCoreTests COMMAND CryptoMathTests)
endif()