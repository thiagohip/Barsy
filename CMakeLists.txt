cmake_minimum_required(VERSION 3.16)

project(Barsy VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(Barsy WIN32
    src/main.cpp
    src/gui/MainWindow.h
    src/gui/MainWindow.cpp
)

target_include_directories(Barsy PRIVATE src)
target_link_libraries(Barsy PRIVATE Qt6::Widgets)

if(WIN32)
    get_target_property(QT_QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(QT_BIN_DIR "${QT_QMAKE_EXECUTABLE}" DIRECTORY)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT_BIN_DIR}")

    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET Barsy POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                --compiler-runtime
                --no-translations
                "$<TARGET_FILE:Barsy>"
            COMMENT "Deploying Qt runtime with windeployqt"
            VERBATIM
        )
    endif()
endif()
