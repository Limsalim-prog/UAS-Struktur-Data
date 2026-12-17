cmake_minimum_required(VERSION 3.16)

project(Parawisata_Strukdat VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

qt_add_executable(Parawisata_Strukdat
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    wisata_model.cpp
    wisata_model.h
    linked_list.h
    queue_wisata.h
    tree_kategori.h
)

target_link_libraries(Parawisata_Strukdat PRIVATE
    Qt6::Core
    Qt6::Widgets
)

set_target_properties(Parawisata_Strukdat PROPERTIES
    WIN32_EXECUTABLE TRUE
)
