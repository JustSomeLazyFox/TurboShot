cmake_minimum_required(VERSION 3.10)
project(TurboShot)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(DEPS REQUIRED gtkmm-4.0 gtk4-layer-shell-0)

add_executable(turboshot main.cpp logger.cpp)

target_include_directories(turboshot PRIVATE ${DEPS_INCLUDE_DIRS})
target_link_libraries(turboshot PRIVATE ${DEPS_LIBRARIES})
