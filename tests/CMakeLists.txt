# Each .cpp file here is a program that ctest runs. It is right if it compiles
# without a warning and returns 0.
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
endif()
if(NOT CTC_MODULE)
  set(CMAKE_CXX_SCAN_FOR_MODULES OFF) # which takes as long as building the small tests
endif()

# add_program(NAME SOURCES...): a program that ctest runs.
function(add_program name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE ctc)
  if(MSVC)
    target_compile_options(${name} PRIVATE /utf-8 /permissive- /W4 $<$<BOOL:${CTC_STRICT}>:/WX>)
  else()
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wconversion -pedantic $<$<BOOL:${CTC_STRICT}>:-Werror>)
  endif()
  add_test(NAME ${name} COMMAND ${name})
endfunction()

# add_programs(PREFIX FILES...): one program for each file.
function(add_programs prefix)
  foreach(source IN LISTS ARGN)
    get_filename_component(name ${source} NAME_WE)
    add_program(${prefix}-${name} ${source})
  endforeach()
endfunction()

file(GLOB sources CONFIGURE_DEPENDS *.cpp)
add_programs(test ${sources})

if(NOT CMAKE_CXX_STANDARD EQUAL 17)
  # They were written for the first version of ctc, and stay as they are. One of
  # them is right as soon as it compiles, and so it has no main() of its own.
  file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/main.cpp "int main() {}\n")
  add_library(empty-main STATIC ${CMAKE_CURRENT_BINARY_DIR}/main.cpp)
  link_libraries(empty-main)
  file(GLOB sources CONFIGURE_DEPENDS cxx20/*.cpp)
  add_programs(cxx20 ${sources})
  file(GLOB sources CONFIGURE_DEPENDS ../examples/*.cpp)
  add_programs(example ${sources})
endif()

if(CTC_MODULE)
  add_program(module module/import.cpp)
endif()
