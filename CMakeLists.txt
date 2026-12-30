cmake_minimum_required(VERSION 3.14...4.3)
project(
  ctc
  VERSION 0.3.0
  DESCRIPTION "Containers like those of the standard library, for values that the compiler works out"
  HOMEPAGE_URL "https://github.com/alexios-angel/compile-time-containers"
  LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(CTC_IS_TOP ON)
else()
  set(CTC_IS_TOP OFF)
endif()
set(CTC_CXX_STANDARD 17 CACHE STRING "The oldest C++ that a user of ctc may choose: 17, 20 or 23")
option(CTC_BUILD_TESTS "Build the tests and examples, which ctest runs" ${CTC_IS_TOP})
option(CTC_MODULE "Build the module ctc, which needs C++20 and CMake 3.28" OFF)
option(CTC_STRICT "Treat warnings as errors, for work on ctc itself" OFF)

include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

if(CTC_MODULE)
  include(cmake/module.cmake)
else()
  add_library(ctc INTERFACE)
  target_compile_features(ctc INTERFACE cxx_std_${CTC_CXX_STANDARD})
  target_include_directories(ctc INTERFACE $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
                                           $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
  install(TARGETS ctc EXPORT ctc-targets)
  install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} FILES_MATCHING PATTERN *.hpp)
endif()
add_library(ctc::ctc ALIAS ctc)

if(CTC_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

# What find_package(ctc) and pkg-config read.
set(CTC_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/ctc)
configure_package_config_file(cmake/ctc-config.cmake.in ctc-config.cmake INSTALL_DESTINATION ${CTC_CMAKE_DIR})
write_basic_package_version_file(ctc-config-version.cmake COMPATIBILITY SameMinorVersion ARCH_INDEPENDENT)
install(FILES ${PROJECT_BINARY_DIR}/ctc-config.cmake ${PROJECT_BINARY_DIR}/ctc-config-version.cmake
        DESTINATION ${CTC_CMAKE_DIR})
install(EXPORT ctc-targets NAMESPACE ctc:: DESTINATION ${CTC_CMAKE_DIR})
configure_file(cmake/ctc.pc.in ctc.pc @ONLY)
install(FILES ${PROJECT_BINARY_DIR}/ctc.pc DESTINATION ${CMAKE_INSTALL_DATADIR}/pkgconfig)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DOCDIR})

# cpack -G DEB, RPM, TGZ or ZIP makes a package from a build folder. It has only
# text in it, which is the same for every system and processor.
if(CTC_IS_TOP)
  set(CPACK_PACKAGE_FILE_NAME ${PROJECT_NAME}-${PROJECT_VERSION})
  set(CPACK_PACKAGE_CONTACT "${PROJECT_HOMEPAGE_URL}/issues")
  set(CPACK_DEBIAN_PACKAGE_NAME libctc-dev)
  set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE all)
  set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
  set(CPACK_RPM_PACKAGE_NAME libctc-devel)
  set(CPACK_RPM_PACKAGE_ARCHITECTURE noarch)
  include(CPack)
endif()
