include(FetchContent)

# Declare the external dependency (used when no local override is active)
FetchContent_Declare(
    embedded_hal_drivers
    GIT_REPOSITORY https://github.com/GraysonGilbert/embedded-hal-drivers.git
    GIT_TAG        main # Pin to a release tag (e.g. v0.1.0) or commit SHA once pushed
)

# Download (if needed) and add the repo's CMakeLists.txt into this build
FetchContent_MakeAvailable(embedded_hal_drivers)