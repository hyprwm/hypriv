cmake_minimum_required(VERSION 3.19)

file(READ "${CMAKE_SOURCE_DIR}/VERSION" VER_RAW)
string(STRIP ${VER_RAW} HYPRIV_VERSION)

add_compile_definitions(HYPRIV_VERSION="${HYPRIV_VERSION}")

project(
  hypriv
  VERSION ${HYPRIV_VERSION}
  DESCRIPTION "An image viewer for Wayland compositors")

include(CTest)
include(GNUInstallDirs)

find_package(PkgConfig REQUIRED)
pkg_check_modules(
  deps
  REQUIRED
  IMPORTED_TARGET
  cairo
  exiv2
  hyprtoolkit>=0.7.0
  hyprutils>=0.14.4
  libdrm
  pixman-1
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
  set(BUILD_TESTING ON)
else()
  add_compile_options(-O3)
  message(STATUS "Configuring hypriv in Release")
  set(BUILD_TESTING OFF)
endif()

file(GLOB_RECURSE SRCFILES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(hypriv ${SRCFILES})

target_link_libraries(hypriv PkgConfig::deps)

# Tests
if(BUILD_TESTING)
  enable_testing()

  find_package(GTest CONFIG REQUIRED)
  include(GoogleTest)

  file(GLOB_RECURSE TESTFILES CONFIGURE_DEPENDS "tests/*.cpp")
  list(FILTER SRCFILES EXCLUDE REGEX "src/main.cpp$")

  add_executable(hypriv_tests ${TESTFILES} ${SRCFILES})
  target_include_directories(hypriv_tests PRIVATE "./src")
  target_link_libraries(hypriv_tests PRIVATE GTest::gtest_main PkgConfig::deps)

  gtest_discover_tests(hypriv_tests)
endif()

install(
  FILES contrib/hypriv.desktop
  DESTINATION "share/applications")

install(TARGETS hypriv)
