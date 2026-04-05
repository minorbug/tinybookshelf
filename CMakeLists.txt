cmake_minimum_required(VERSION 3.16)
project(tinybookshelf VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets Network Multimedia Svg)

add_executable(tinybookshelf
    resources/resources.qrc
    src/main.cpp
    src/ConfigManager.cpp
    src/ApiClient.cpp
    src/Theme.cpp
    src/AudioEngine.cpp
    src/ProgressSync.cpp
    src/CoverCache.cpp
    src/LibraryModel.cpp
    src/BookmarkManager.cpp
    src/LibraryView.cpp
    src/PlayerBar.cpp
    src/ItemDetailView.cpp
    src/BookmarkDialog.cpp
    src/MainWindow.cpp
)

target_link_libraries(tinybookshelf PRIVATE
    Qt5::Widgets
    Qt5::Network
    Qt5::Multimedia
    Qt5::Svg
)

enable_testing()
add_subdirectory(tests)
