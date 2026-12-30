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
    # Without /permissive-, because CMake doesn't set it for anybody. From C++20 on, cl does it by itself.
    target_compile_options(${name} PRIVATE /utf-8 /W4 $<$<BOOL:${CTC_STRICT}>:/WX>)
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

# These need C++20. For ctc, GCC 9 has only C++17, whatever it is asked for.
if(NOT CMAKE_CXX_STANDARD EQUAL 17
   AND NOT (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 10))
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

# All containers without a header of std. The compiler isn't told where those
# are, and would find none.
if(NOT MSVC)
  add_program(without-std without-std/main.cpp)
  target_compile_definitions(without-std PRIVATE CTC_STD_HEADER="std.hpp")
  target_include_directories(without-std PRIVATE without-std)
  # clang says that it doesn't need -stdlib=libc++ then.
  target_compile_options(without-std PRIVATE -nostdinc++
    $<$<CXX_COMPILER_ID:Clang,AppleClang>:-Wno-unused-command-line-argument>)
endif()

# One program with files of both standards.
if(CMAKE_CXX_STANDARD EQUAL 20 AND NOT MSVC)
  foreach(standard 17 20)
    add_library(part-in-cpp${standard} OBJECT two-standards/part.cpp)
    target_include_directories(part-in-cpp${standard} PRIVATE ${PROJECT_SOURCE_DIR}/include)
    target_compile_definitions(part-in-cpp${standard} PRIVATE STANDARD=${standard})
    set_target_properties(part-in-cpp${standard} PROPERTIES CXX_STANDARD ${standard})
  endforeach()
  add_program(two-standards two-standards/main.cpp $<TARGET_OBJECTS:part-in-cpp17> $<TARGET_OBJECTS:part-in-cpp20>)
endif()

# Programs that must not compile. The first line of each is a part of what the
# compiler has to say.
file(GLOB sources CONFIGURE_DEPENDS refused/*.cpp)
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  list(FILTER sources EXCLUDE REGEX "refused/nested") # which is right
endif()
foreach(source IN LISTS sources)
  get_filename_component(name ${source} NAME_WE)
  file(STRINGS ${source} says LIMIT_COUNT 1)
  string(REPLACE "// " "" says "${says}")
  add_library(refused-${name} OBJECT EXCLUDE_FROM_ALL ${source})
  if(name STREQUAL old_standard) # With the target ctc, CMake would take a newer one.
    target_include_directories(refused-${name} PRIVATE ${PROJECT_SOURCE_DIR}/include)
    set_target_properties(refused-${name} PROPERTIES CXX_STANDARD 14)
  else()
    target_link_libraries(refused-${name} PRIVATE ctc)
  endif()
  target_compile_options(refused-${name} PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/diagnostics:caret>)
  add_test(NAME refused-${name}
           COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target refused-${name})
  set_tests_properties(refused-${name} PROPERTIES PASS_REGULAR_EXPRESSION "${says}" RESOURCE_LOCK build)
endforeach()
