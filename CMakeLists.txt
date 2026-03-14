cmake_minimum_required(VERSION 3.31)

set(VCPKG_DISABLE_METRICS ON)
set(VCPKG_INSTALL_OPTIONS "--no-print-usage")

project(
        VRButtonRemapper
        VERSION 1.0.0
        LANGUAGES CXX
)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

# Build options
option(AUTO_PLUGIN_DEPLOYMENT "Copy the build output to env:AUTO_PLUGIN_DEPLOYMENT_DIRS." OFF)
option(ZIP_TO_DIST "Zip the build output to their own 7z file in .\\dist." OFF)

message(STATUS "")
message(STATUS "==== Plugin Build Configuration ====")
message(STATUS "  Auto plugin deployment: ${AUTO_PLUGIN_DEPLOYMENT}")
message(STATUS "  Zip to dist:            ${ZIP_TO_DIST}")
message(STATUS "====================================")

# Add CMake features
include(XSEPlugin)

# Handle packaging
include(Packaging)
