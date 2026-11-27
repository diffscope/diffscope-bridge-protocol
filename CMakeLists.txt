cmake_minimum_required(VERSION 3.19)

project(DiffScopeBridgeProtocol VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(DiffScopeBridgeProtocol INTERFACE)
add_library(DiffScopeBridgeProtocol::DiffScopeBridgeProtocol ALIAS DiffScopeBridgeProtocol)

target_compile_features(DiffScopeBridgeProtocol INTERFACE cxx_std_20)
target_include_directories(DiffScopeBridgeProtocol INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

install(TARGETS DiffScopeBridgeProtocol
    EXPORT DiffScopeBridgeProtocolTargets
)

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/include/DiffScopeBridgeProtocol.h"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

install(EXPORT DiffScopeBridgeProtocolTargets
    FILE DiffScopeBridgeProtocolTargets.cmake
    NAMESPACE DiffScopeBridgeProtocol::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/DiffScopeBridgeProtocol"
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/DiffScopeBridgeProtocolConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/DiffScopeBridgeProtocolConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/DiffScopeBridgeProtocol"
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/DiffScopeBridgeProtocolConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/DiffScopeBridgeProtocolConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/DiffScopeBridgeProtocolConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/DiffScopeBridgeProtocol"
)

export(EXPORT DiffScopeBridgeProtocolTargets
    FILE "${CMAKE_CURRENT_BINARY_DIR}/DiffScopeBridgeProtocolTargets.cmake"
    NAMESPACE DiffScopeBridgeProtocol::
)
