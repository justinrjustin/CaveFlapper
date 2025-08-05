# The minimum version of CMake required for this project.
cmake_minimum_required(VERSION 3.28)

# Set the project name and the C++ standard to C++17.
project(CaveFlapper CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # Generates compile_commands.json

# Add cmake modules path for custom find modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Modules")

# --- LIBRARY FINDING ---
# On desktop, we find libraries using CMake's standard find_package.
# Vcpkg will provide the necessary targets for all of these.
if(NOT EMSCRIPTEN)
    find_package(SDL2 REQUIRED)
    find_package(SDL2_image CONFIG REQUIRED)
    find_package(SDL2_ttf CONFIG REQUIRED)
    find_package(SDL2_mixer REQUIRED)
    find_package(tmxlite REQUIRED)
    find_package(ZLIB REQUIRED)
    find_package(PNG REQUIRED)
    find_package(zstd CONFIG REQUIRED)
    find_package(pugixml CONFIG REQUIRED)
endif()

# Define the common source files
set(COMMON_SOURCES
    main.cpp
    Camera.cpp
    Game.cpp
    Player.cpp
    Level.cpp
    TextureManager.cpp
    TextRenderer.cpp
    Collision.cpp
)

# --- START OF PLATFORM-SPECIFIC CONFIGURATION ---
if(EMSCRIPTEN)
    # --- Emscripten Build ---
    # The EMSCRIPTEN toolchain handles most dependencies via ports.
    # We define all of our flags and settings here.
    add_compile_definitions(SDL_MAIN_HANDLED)
    add_compile_definitions(EMSCRIPTEN)
    list(APPEND COMMON_SOURCES AssetPathUtil_Web.cpp)

    # Add the executable and configure it with Emscripten-specific flags.
    add_executable(CaveFlapper ${COMMON_SOURCES})

    # For Emscripten, we use the built-in ports system for SDL2
    # The SDL2 libraries are handled by both compiler and linker flags
    set_target_properties(CaveFlapper PROPERTIES
            COMPILE_FLAGS "-s USE_SDL=2 -s USE_SDL_IMAGE=2 -s USE_SDL_TTF=2 -s USE_SDL_MIXER=2"
            LINK_FLAGS "-s USE_SDL=2 -s USE_SDL_IMAGE=2 -s USE_SDL_TTF=2 -s USE_SDL_MIXER=2 -s USE_ZLIB=1 -s USE_LIBPNG=1 -s SDL2_IMAGE_FORMATS='[\"png\"]' -s ALLOW_MEMORY_GROWTH=1 -s EXPORTED_FUNCTIONS=['_main','_StartGame'] -s EXPORTED_RUNTIME_METHODS=['ccall','cwrap'] -s FORCE_FILESYSTEM=1 --embed-file ${CMAKE_CURRENT_BINARY_DIR}/assets@assets"
    )

    # Copy assets to build directory BEFORE linking (PRE_BUILD instead of POST_BUILD)
    add_custom_command(
        TARGET CaveFlapper PRE_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "${CMAKE_CURRENT_BINARY_DIR}/assets"
        COMMENT "Copying assets to build directory before linking"
    )

    # For Emscripten, we manually link tmxlite, pugixml, and zstd from vcpkg
    # SDL2 libraries are handled by Emscripten ports
    set(TMXLITE_INCLUDE_DIR "$ENV{VCPKG_ROOT}/installed/wasm32-emscripten/include")
    set(TMXLITE_LIBRARY "$ENV{VCPKG_ROOT}/installed/wasm32-emscripten/lib/libtmxlite-s.a")
    set(PUGIXML_LIBRARY "$ENV{VCPKG_ROOT}/installed/wasm32-emscripten/lib/libpugixml.a")
    set(ZSTD_LIBRARY "$ENV{VCPKG_ROOT}/installed/wasm32-emscripten/lib/libzstd.a")

    target_include_directories(CaveFlapper PRIVATE ${TMXLITE_INCLUDE_DIR})
    target_link_libraries(CaveFlapper
        PRIVATE
        ${TMXLITE_LIBRARY}
        ${PUGIXML_LIBRARY}
        ${ZSTD_LIBRARY}
    )
    
elseif(APPLE)
    # --- macOS Build ---
    add_compile_definitions(SDL_MAIN_HANDLED)
    
    # Add debug mode for debug builds only
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_definitions(_DEBUG)
    endif()
    list(APPEND COMMON_SOURCES AssetPathUtil.mm)
    add_executable(CaveFlapper MACOSX_BUNDLE ${COMMON_SOURCES})

    set_target_properties(CaveFlapper PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.J.CaveFlapper"
        MACOSX_BUNDLE_NAME "Cave Flapper"
        MACOSX_BUNDLE_ICON_FILE "CaveFlapper.icns"
    )

    # Link all required libraries and frameworks for macOS.
    target_link_libraries(CaveFlapper
        PRIVATE
        SDL2::SDL2main
        SDL2::SDL2
        SDL2_image::SDL2_image
        SDL2_ttf::SDL2_ttf
        SDL2_mixer::SDL2_mixer
        tmxlite::tmxlite
        pugixml::pugixml
        zstd::libzstd
        Threads::Threads
        ${COREFOUNDATION_LIBRARY}
        ${FOUNDATION_LIBRARY}
    )

    # Link system zlib (libz) for tmxlite
    find_library(ZLIB_LIBRARY z)
    target_link_libraries(CaveFlapper PRIVATE ${ZLIB_LIBRARY})

    # Link macOS frameworks and libraries
    find_library(COREFOUNDATION_LIBRARY CoreFoundation)
    find_library(FOUNDATION_LIBRARY Foundation)
    target_link_libraries(CaveFlapper PRIVATE ${COREFOUNDATION_LIBRARY} ${FOUNDATION_LIBRARY})

    # Custom commands to copy assets and the icon into the .app bundle.
    add_custom_command(TARGET CaveFlapper POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_BUNDLE_DIR:CaveFlapper>/Contents/Resources/assets"
    )
    add_custom_command(TARGET CaveFlapper POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/CaveFlapper.icns"
        "$<TARGET_BUNDLE_DIR:CaveFlapper>/Contents/Resources/"
    )
    
else()
    # --- Unsupported Platform ---
    message(FATAL_ERROR "Unsupported platform. Only macOS and Emscripten are supported.")
endif()

# This is the final step to define the install rules.
# The install rules will create a distributable package.
if(NOT EMSCRIPTEN)
    # This rule installs the executable.
    install(TARGETS CaveFlapper
        RUNTIME DESTINATION bin
        BUNDLE DESTINATION .
    )
    # This rule installs the assets folder.
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        DESTINATION "share/${PROJECT_NAME}/assets"
        COMPONENT app_bundle_resources
    )
endif()