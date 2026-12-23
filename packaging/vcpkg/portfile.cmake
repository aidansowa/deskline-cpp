# Template only. Replace SHA512 after the public v0.1.0 tag exists.
# The all-zero value is a pending-hash placeholder, not a valid hash.
vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO aidansowa/deskline-cpp
    REF "v${VERSION}"
    SHA512 00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
    HEAD_REF main
)

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DDESKLINE_BUILD_TESTS=OFF
        -DDESKLINE_BUILD_EXAMPLES=OFF
)

vcpkg_cmake_install()
vcpkg_cmake_config_fixup(
    PACKAGE_NAME deskline
    CONFIG_PATH lib/cmake/deskline
)

file(REMOVE_RECURSE
    "${CURRENT_PACKAGES_DIR}/debug/include"
    "${CURRENT_PACKAGES_DIR}/debug/share"
)
file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage"
    DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
