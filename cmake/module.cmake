# ctc as a C++ module: `import ctc;`
if(CMAKE_VERSION VERSION_LESS 3.28)
  message(FATAL_ERROR "The module ctc needs CMake 3.28 or newer")
endif()
file(GLOB_RECURSE CTC_HEADERS CONFIGURE_DEPENDS include/*.hpp)
add_library(ctc)
target_sources(
  ctc
  PUBLIC FILE_SET CXX_MODULES FILES ctc.cppm
  PUBLIC FILE_SET HEADERS BASE_DIRS include FILES ${CTC_HEADERS})
target_compile_features(ctc PUBLIC cxx_std_20)
install(
  TARGETS ctc
  EXPORT ctc-targets
  FILE_SET CXX_MODULES DESTINATION ${CMAKE_INSTALL_LIBDIR}/cxx/ctc
  FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
