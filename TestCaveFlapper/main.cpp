#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>
#include <iostream>
#include <thread>
#include <chrono>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "Game.h"

// A global pointer to the game object, allowing the main loop to access it.
Game* game = nullptr;

// A wrapper function that calls the game's core loop methods.
void main_loop_wrapper() {
    if (game) {
        // We moved the deltaTime calculation to the Game class's tick() method
        // This wrapper is now just a simple call to the game's tick.
        game->tick();
    }
}

#ifdef __EMSCRIPTEN__
// This function will be called from JavaScript to start the game.
// The EMSCRIPTEN_KEEPALIVE macro prevents the linker from removing this function.
extern "C" {
    EMSCRIPTEN_KEEPALIVE
    void StartGame(void) {
        std::cout << "=== StartGame() called! ===" << std::endl;
        std::cout << "StartGame function is available!" << std::endl;
        
        if (!game) {
            std::cout << "Creating new game..." << std::endl;
            
            int logicalWidth = 1280;
            int logicalHeight = 800;
            
            // On Emscripten, we don't pass the title/size to init, as the window is already created.
            game = new Game(logicalWidth, logicalHeight);
            if (!game->init()) { // Call the simplified init()
                std::cerr << "Game initialization failed!\n";
                game->cleanup();
                delete game;
                game = nullptr;
                return;
            }
            
            std::cout << "Game initialized successfully!" << std::endl;
            
            // Cancel any existing main loop first
            emscripten_cancel_main_loop();
            std::cout << "Cancelled any existing main loop" << std::endl;
            
            // Use emscripten_set_main_loop for web builds
            // The value '0' requests a frame from the browser as soon as possible,
            // using requestAnimationFrame for better performance.
            emscripten_set_main_loop(main_loop_wrapper, 0, 1);
            std::cout << "Main loop started!" << std::endl;
        } else {
            std::cerr << "Game is already running!\n";
        }
    }
}
#endif

// The main entry point for both desktop and Emscripten builds.
// This function will handle cleanup for desktop builds only.
int main(int argc, char* argv[]) {
    // Perform standard SDL initializations here.
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return 1;
    }

    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        std::cerr << "IMG_Init failed: " << IMG_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    if (TTF_Init() == -1) {
        std::cerr << "TTF_Init failed: " << TTF_GetError() << std::endl;
        IMG_Quit();
        SDL_Quit();
        return 1;
    }
    
    // Mix_Init requires explicit cleanup, but the linker flags handle the library loading
    // so this code is still useful for checking if it loaded and setting flags.
    if (Mix_Init(MIX_INIT_OGG) == 0) {
        std::cerr << "Mix_Init failed: " << Mix_GetError() << std::endl;
        TTF_Quit();
        IMG_Quit();
        SDL_Quit();
        return 1;
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) < 0) {
        std::cerr << "Mix_OpenAudio failed: " << Mix_GetError() << std::endl;
        Mix_Quit();
        TTF_Quit();
        IMG_Quit();
        SDL_Quit();
        return 1;
    }

    #ifndef __EMSCRIPTEN__
    // This code path is for desktop builds only.
    int logicalWidth = 1280;
    int logicalHeight = 800;

    game = new Game(logicalWidth, logicalHeight);
    if (!game->init("Cave Flapper", logicalWidth, logicalHeight)) {
        std::cerr << "Game initialization failed!\n";
        game->cleanup();
        delete game;
        game = nullptr;
        Mix_CloseAudio(); Mix_Quit(); IMG_Quit(); TTF_Quit(); SDL_Quit();
        return 1;
    }

    game->run(); // Start the game loop for desktop.
    
    // Cleanup for desktop builds.
    // Note: cleanup() is called in the destructor, so we don't need to call it explicitly
    delete game;
    
    Mix_CloseAudio();
    Mix_Quit();
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    #else

    return 0;
    #endif

    return 0;
}