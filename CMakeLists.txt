cmake_minimum_required(VERSION 3.16)
# Not published yet: this package is not in vcpkg or Conan Center,
# and the registry name has not been reserved.
project(deskline VERSION 0.1.0 LANGUAGES CXX
  DESCRIPTION "C++ SDK for the Deskline unified API across business tool connectors, with Vault sessions, dispatch, records, reports, webhooks, and a change feed."
  HOMEPAGE_URL "https://deskline.dev")

add_library(deskline INTERFACE)
add_library(deskline::deskline ALIAS deskline)
target_include_directories(deskline INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_compile_features(deskline INTERFACE cxx_std_17)

find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(nlohmann_json REQUIRED)
target_link_libraries(deskline INTERFACE
  CURL::libcurl
  OpenSSL::Crypto
  nlohmann_json::nlohmann_json)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(DESKLINE_CMAKE_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/deskline")

install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(TARGETS deskline EXPORT desklineTargets)
install(EXPORT desklineTargets
  NAMESPACE deskline::
  DESTINATION "${DESKLINE_CMAKE_INSTALL_DIR}")

configure_package_config_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/desklineConfig.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/desklineConfig.cmake"
  INSTALL_DESTINATION "${DESKLINE_CMAKE_INSTALL_DIR}")
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/desklineConfigVersion.cmake"
  VERSION "${PROJECT_VERSION}"
  COMPATIBILITY SameMinorVersion)
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/desklineConfig.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/desklineConfigVersion.cmake"
  DESTINATION "${DESKLINE_CMAKE_INSTALL_DIR}")
install(FILES README.md CHANGELOG.md LICENSE
  DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/deskline")

option(DESKLINE_BUILD_TESTS "Build Deskline C++ SDK tests" OFF)
option(DESKLINE_BUILD_EXAMPLES "Build Deskline C++ SDK examples" OFF)

if(DESKLINE_BUILD_TESTS)
  enable_testing()
  add_executable(deskline_test_client tests/test_client.cpp)
  target_link_libraries(deskline_test_client PRIVATE deskline)
  add_test(NAME deskline_test_client COMMAND deskline_test_client)
endif()

if(DESKLINE_BUILD_EXAMPLES)
  add_executable(deskline_sample_quickstart examples/sample_quickstart.cpp)
  target_link_libraries(deskline_sample_quickstart PRIVATE deskline)
endif()
