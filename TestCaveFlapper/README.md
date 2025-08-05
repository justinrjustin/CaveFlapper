# CaveFlapper - WebAssembly Game

A C++ game compiled to WebAssembly using Emscripten, featuring a bat navigating through cave environments.

## Features

- **Cross-platform**: Runs on macOS, Windows, Linux, and Web browsers
- **WebAssembly**: Compiled from C++ for web deployment
- **SDL2**: Graphics, audio, and input handling
- **TMX Support**: Level loading from Tiled map editor
- **Responsive Design**: Adapts to different screen sizes

## Prerequisites if you want to download the game as a macOS.app locally on your computer

### Required Software

1. **CMake** (version 3.28 or higher)
2. **C++ Compiler** (Clang, GCC, or MSVC)
3. **vcpkg** (C++ package manager)
4. **Emscripten** (for WebAssembly builds)

### Environment Setup

1. **Install vcpkg:**
   ```bash
   git clone https://github.com/Microsoft/vcpkg.git
   cd vcpkg
   ./bootstrap-vcpkg.sh
   ```

2. **Set VCPKG_ROOT environment variable:**
   ```bash
   # Add to your shell profile (~/.bashrc, ~/.zshrc, etc.)
   export VCPKG_ROOT=/path/to/your/vcpkg
   ```

3. **Install dependencies:**
   ```bash
   # For macOS
   $VCPKG_ROOT/vcpkg install sdl2 sdl2-image sdl2-ttf sdl2-mixer tmxlite pugixml zstd:arm64-osx
   
   # For WebAssembly
   $VCPKG_ROOT/vcpkg install tmxlite pugixml zstd:wasm32-emscripten
   ```

4. **Install Emscripten:**
   ```bash
   git clone https://github.com/emscripten-core/emsdk.git
   cd emsdk
   ./emsdk install latest
   ./emsdk activate latest
   source ./emsdk_env.sh
   ```

## Building

### macOS Build

```bash
# Debug build
cmake --preset default
cmake --build cmake-build-debug

# Release build
cmake --preset release
cmake --build cmake-build-release
```

### WebAssembly Build

```bash
# Create build directory
mkdir build_web_emscripten
cd build_web_emscripten

# Configure with Emscripten
emcmake cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
make
```

## Running

### macOS
```bash
open cmake-build-release/CaveFlapper.app
```

### Web
1. Serve the `build_web_emscripten` directory with a web server
2. Open `CaveFlapper.html` in a web browser

## Controls

- **Arrow Keys**: Move the bat
- **Space**: Pause/Resume
- **R**: Restart level
- **ESC**: Return to menu

## Project Structure

```
TestCaveFlapper/
├── assets/                 # Game assets (images, sounds, levels)
├── cmake/                  # CMake modules
├── src/                    # Source files
│   ├── Game.cpp           # Main game logic
│   ├── Player.cpp         # Player character
│   ├── Level.cpp          # Level loading and rendering
│   └── ...
├── CMakeLists.txt         # Build configuration
└── README.md              # This file
```

### macOS Distribution

1. **Build Release:**
   ```bash
   cmake --preset release
   cmake --build cmake-build-release
   ```

2. **Create DMG:**
   - Use macOS Disk Utility to create a DMG
   - Include the `.app` bundle and assets


### Environment Variables

Required environment variables:
- `VCPKG_ROOT`: Path to vcpkg installation
- `EMSDK`: Path to Emscripten SDK (for web builds)

## License

This project is licensed under the MIT License - see the [LICENSE.md](LICENSE.md) file for details.

## Acknowledgments

- Built with SDL2 for cross-platform graphics and audio
- WebAssembly compilation powered by Emscripten
- Level design using Tiled Map Editor
- Font rendering with SDL2_ttf
