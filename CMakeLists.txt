cmake_minimum_required(VERSION 3.14)
project(unirate VERSION 0.1.0 LANGUAGES C)

option(UNIRATE_BUILD_TESTS "Build the unit tests" OFF)
option(UNIRATE_BUILD_EXAMPLES "Build the examples" OFF)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

find_package(CURL REQUIRED)

add_library(unirate src/unirate.c)
add_library(unirate::unirate ALIAS unirate)
target_include_directories(unirate PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(unirate PRIVATE CURL::libcurl)
if(NOT WIN32)
  target_link_libraries(unirate PRIVATE m)
endif()
set_target_properties(unirate PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON
  VERSION ${PROJECT_VERSION} SOVERSION ${PROJECT_VERSION_MAJOR})
if(MSVC)
  set_target_properties(unirate PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

install(TARGETS unirate EXPORT unirate-targets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/unirate DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT unirate-targets NAMESPACE unirate:: DESTINATION ${CMAKE_INSTALL_DATADIR}/unirate)
configure_package_config_file(cmake/unirate-config.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/unirate-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_DATADIR}/unirate)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/unirate-config-version.cmake
  COMPATIBILITY SameMinorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/unirate-config.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/unirate-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_DATADIR}/unirate)

if(UNIRATE_BUILD_TESTS)
  enable_testing()
  add_executable(unirate_tests tests/test_unirate.c)
  target_link_libraries(unirate_tests PRIVATE unirate)
  add_test(NAME unirate_tests COMMAND unirate_tests)
endif()

if(UNIRATE_BUILD_EXAMPLES)
  add_executable(unirate_example examples/convert.c)
  target_link_libraries(unirate_example PRIVATE unirate)
endif()
