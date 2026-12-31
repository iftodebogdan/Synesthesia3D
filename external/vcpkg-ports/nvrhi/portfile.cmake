vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO NVIDIA-RTX/NVRHI
    REF bf0bbd9b666a7297492beb1999a4ddc0dfded143
    SHA512 1aed6850c2c4645d81efb6fbb4dcfe4a7e26926a2f114993c11df65d0db92bba90f7204995462451f7774284d4f93b881b057dfa900d8a65b158accfc29f6e57
    PATCHES lost-device.patch graphics-state.patch
)

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS "-DCMAKE_PROJECT_nvrhi_INCLUDE=${CMAKE_CURRENT_LIST_DIR}/headers.cmake"
)
vcpkg_cmake_install()

file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE.txt")
