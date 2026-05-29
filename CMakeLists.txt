cmake_minimum_required(VERSION 3.16)
project(GraphAlgoViz LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# CRITICAL: Change this path to where your Qt installation bin lives!

set(CMAKE_PREFIX_PATH "C:/Qt/6.11.1/mingw_64")

find_package(Qt6 COMPONENTS Core Widgets Gui REQUIRED)

add_executable(GraphAlgoViz
    main.cpp
    mainwindow.cpp
    graphengine.cpp
    graphcanvas.cpp
    algorithmrunner.cpp
)

target_link_libraries(GraphAlgoViz PRIVATE Qt6::Core Qt6::Widgets Qt6::Gui)