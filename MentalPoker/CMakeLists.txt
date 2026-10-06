cmake_minimum_required(VERSION 3.16)

project(MentalPoker VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(OpenSSL REQUIRED)
find_package(Boost REQUIRED)

add_executable(MentalPoker
    src/main.cpp
    src/Card.cpp
    src/Deck.cpp
    src/Crypto.cpp
    src/Player.cpp
    src/MentalPoker.cpp
    src/MainWindow.cpp
    src/Card.h
    src/Deck.h
    src/Crypto.h
    src/Player.h
    src/MentalPoker.h
    src/MainWindow.h
)

target_link_libraries(MentalPoker
    PRIVATE
        Qt6::Widgets
        OpenSSL::Crypto
)

target_include_directories(MentalPoker PRIVATE ${Boost_INCLUDE_DIRS})
