cmake_minimum_required(VERSION 3.16)

project(Barsy VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Svg)

add_executable(Barsy WIN32
    src/main.cpp
    src/api/BrapiClient.h
    src/api/BrapiClient.cpp
    src/core/BarsiFilter.h
    src/core/BarsiFilter.cpp
    src/core/EnvConfig.h
    src/core/EnvConfig.cpp
    src/core/Format.h
    src/core/MarketDataService.h
    src/core/MarketDataService.cpp
    src/core/StockData.h
    src/gui/LogoProvider.h
    src/gui/LogoProvider.cpp
    src/gui/MainWindow.h
    src/gui/MainWindow.cpp
    src/gui/PortfolioPanel.h
    src/gui/PortfolioPanel.cpp
    src/gui/StockItemDelegate.h
    src/gui/StockItemDelegate.cpp
    src/gui/StockListModel.h
    src/gui/StockListModel.cpp
    src/gui/StockListPanel.h
    src/gui/StockListPanel.cpp
)

target_include_directories(Barsy PRIVATE src)
target_link_libraries(Barsy PRIVATE Qt6::Widgets Qt6::Network Qt6::Svg)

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
