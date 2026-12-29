cmake_minimum_required(VERSION 3.25)
project(remote_desktop VERSION 0.1.0 LANGUAGES CXX)

include(CTest)
option(REMOTE_DESKTOP_BUILD_UI "Build the Ubuntu LAN viewer" OFF)

add_library(remote_desktop_core STATIC src/core/session_state.cpp)
target_include_directories(remote_desktop_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)
target_compile_features(remote_desktop_core PUBLIC cxx_std_20)
set_target_properties(remote_desktop_core PROPERTIES CXX_EXTENSIONS OFF)

add_executable(session_state_test tests/unit/session_state_test.cpp)
target_link_libraries(session_state_test PRIVATE remote_desktop_core)

foreach(target remote_desktop_core session_state_test)
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|AppleClang|GNU")
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endforeach()

if(BUILD_TESTING)
  add_test(NAME session_state_test COMMAND session_state_test)
endif()

if(REMOTE_DESKTOP_BUILD_UI)
  find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Network)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(LIBVNCCLIENT REQUIRED IMPORTED_TARGET libvncclient)

  add_executable(remote_desktop_viewer
    src/viewer/main.cpp
    src/viewer/vnc_worker.cpp
    src/viewer/vnc_worker.h
  )
  target_link_libraries(remote_desktop_viewer PRIVATE
    Qt6::Widgets Qt6::Network PkgConfig::LIBVNCCLIENT
  )
  target_compile_features(remote_desktop_viewer PRIVATE cxx_std_20)
  set_target_properties(remote_desktop_viewer PROPERTIES
    AUTOMOC ON CXX_EXTENSIONS OFF OUTPUT_NAME remote-desktop-viewer
  )
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|AppleClang|GNU")
    target_compile_options(remote_desktop_viewer PRIVATE
      -Wall -Wextra -Wpedantic -Werror
    )
  endif()

  include(GNUInstallDirs)
  install(TARGETS remote_desktop_viewer
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  )
  if(UNIX AND NOT APPLE)
    install(FILES packaging/remote-desktop-viewer.desktop
      DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
    )
    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGE_NAME remote-desktop-viewer)
    set(CPACK_PACKAGE_VENDOR "Remote Desktop Project")
    set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
    set(CPACK_PACKAGE_CONTACT "Project owner")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS
      "libc6, libqt6widgets6, libqt6network6, libvncclient1, avahi-daemon, avahi-utils, openssh-client"
    )
    include(CPack)
  endif()
endif()
