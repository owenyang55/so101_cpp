cmake_minimum_required(VERSION 3.10.2)


project(main)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON) 
set(CMAKE_CXX_EXTENSIONS off)

add_executable(main main.cpp serialPort/SerialPort.cpp)
target_compile_options(main PRIVATE -Wall -Wextra)
target_include_directories(main PRIVATE serialPort)