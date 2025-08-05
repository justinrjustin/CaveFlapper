# Findtmxlite.cmake - Custom find module for tmxlite library

# Only run this custom script if we are NOT building for Emscripten.
# If EMSCRIPTEN is true, we rely on the vcpkg toolchain to find the library.
if(NOT EMSCRIPTEN AND NOT CMAKE_CROSSCOMPILING_EMULATOR)
    # macOS build
    find_path(tmxlite_INCLUDE_DIR
            NAMES tmxlite/Map.hpp
            PATH_SUFFIXES include
            PATHS $ENV{VCPKG_ROOT}/installed/arm64-osx/include
            NO_DEFAULT_PATH
    )

    find_library(tmxlite_LIBRARY
            NAMES tmxlite-s
            PATH_SUFFIXES lib
            PATHS $ENV{VCPKG_ROOT}/installed/arm64-osx/lib
            NO_DEFAULT_PATH
    )

    include(FindPackageHandleStandardArgs)
    find_package_handle_standard_args(tmxlite
            REQUIRED_VARS tmxlite_INCLUDE_DIR tmxlite_LIBRARY
    )

    if(tmxlite_FOUND)
        set(tmxlite_INCLUDE_DIRS ${tmxlite_INCLUDE_DIR})
        set(tmxlite_LIBRARIES ${tmxlite_LIBRARY})

        add_library(tmxlite::tmxlite UNKNOWN IMPORTED)
        set_target_properties(tmxlite::tmxlite PROPERTIES
                IMPORTED_LOCATION "${tmxlite_LIBRARY}"
                INTERFACE_INCLUDE_DIRECTORIES "${tmxlite_INCLUDE_DIR}"
        )
    endif()
else()
    # Emscripten build - use wasm32-emscripten triplet
    find_path(tmxlite_INCLUDE_DIR
            NAMES tmxlite/Map.hpp
            PATHS $ENV{VCPKG_ROOT}/installed/wasm32-emscripten/include
            NO_DEFAULT_PATH
    )

    find_library(tmxlite_LIBRARY
            NAMES tmxlite-s
            PATHS $ENV{VCPKG_ROOT}/installed/wasm32-emscripten/lib
            NO_DEFAULT_PATH
    )

    include(FindPackageHandleStandardArgs)
    find_package_handle_standard_args(tmxlite
            REQUIRED_VARS tmxlite_INCLUDE_DIR tmxlite_LIBRARY
    )

    if(tmxlite_FOUND)
        set(tmxlite_INCLUDE_DIRS ${tmxlite_INCLUDE_DIR})
        set(tmxlite_LIBRARIES ${tmxlite_LIBRARY})

        add_library(tmxlite::tmxlite UNKNOWN IMPORTED)
        set_target_properties(tmxlite::tmxlite PROPERTIES
                IMPORTED_LOCATION "${tmxlite_LIBRARY}"
                INTERFACE_INCLUDE_DIRECTORIES "${tmxlite_INCLUDE_DIR}"
        )
    endif()
endif()