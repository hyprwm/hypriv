cmake_minimum_required(VERSION 3.19)

file(READ "${CMAKE_SOURCE_DIR}/VERSION" VER_RAW)
string(STRIP ${VER_RAW} HYPRIV_VERSION)

add_compile_definitions(HYPRIV_VERSION="${HYPRIV_VERSION}")

project(
  hypriv
  VERSION ${HYPRIV_VERSION}
  DESCRIPTION "An image viewer for Wayland compositors")

include(GNUInstallDirs)

find_package(PkgConfig REQUIRED)
pkg_check_modules(
  deps
  REQUIRED
  IMPORTED_TARGET
  hyprtoolkit>=0.7.0
  hyprutils>=0.14.4
  xkbcommon)

set(CMAKE_CXX_STANDARD 23)
add_compile_options(
  -Wall
  -Wextra
  -Wno-unused-parameter
  -Wno-unused-value
  -Wno-missing-field-initializers
  -Wpedantic)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

if(CMAKE_BUILD_TYPE MATCHES Debug OR CMAKE_BUILD_TYPE MATCHES DEBUG)
  message(STATUS "Configuring hypriv in Debug")
  add_compile_definitions(HYPRIV_DEBUG)
else()
  add_compile_options(-O3)
  message(STATUS "Configuring hypriv in Release")
endif()

file(GLOB_RECURSE SRCFILES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(hypriv ${SRCFILES})

target_link_libraries(hypriv PkgConfig::deps)

install(TARGETS hypriv)
