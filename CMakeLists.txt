cmake_minimum_required(VERSION 3.25)
project(remote_desktop VERSION 0.1.0 LANGUAGES CXX)

include(CTest)

add_library(remote_desktop_core STATIC
  src/core/session_state.cpp
)
target_include_directories(remote_desktop_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_compile_features(remote_desktop_core PUBLIC cxx_std_20)
set_target_properties(remote_desktop_core PROPERTIES
  CXX_EXTENSIONS OFF
)

add_executable(session_state_test
  tests/unit/session_state_test.cpp
)
target_link_libraries(session_state_test PRIVATE remote_desktop_core)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|AppleClang|GNU")
  foreach(target remote_desktop_core session_state_test)
    target_compile_options(${target} PRIVATE
      -Wall -Wextra -Wpedantic -Werror
    )
  endforeach()
endif()

if(BUILD_TESTING)
  add_test(NAME session_state_test COMMAND session_state_test)
endif()
