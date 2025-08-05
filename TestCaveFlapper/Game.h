#pragma once

// Standard Library Includes 
#include <string>
#include <memory> // For std::unique_ptr for automatic memory management
#include <vector> // For controlsLines

// SDL2 Library Includes 
#include <SDL.h>
#include <SDL2/SDL_mixer.h>
#include <SDL_ttf.h>

// Forward Declarations to avoid circular includes and reduce compile time 
// These are declarations for classes that the Game class uses pointers to.
class Camera;
class Player;
class Level;
class TextureManager;
class TextRenderer;

// Game State Enum 
// Defines the possible states of the game, used to control logic and rendering.
enum GameState {
    INTRO,
    GAME,
    PAUSED,
    CONTROLS,
    LEVEL_COMPLETED,
    DYING
};

// Game Class Definition
// The main class that encapsulates the entire game loop and its components.
class Game {
public:
    // Constructors and Destructor
    Game(int logicalW, int logicalH);
    ~Game(); // Destructor to handle cleanup

    // Core Game Loop Methods
    bool init(const std::string& title, int width, int height); // Initializes SDL, window, renderer, and components
    bool init(); // Emscripten-specific init without parameters
    void run(); // Contains the main game loop (for desktop builds)

    // Emscripten-specific methods (public for external access)
    // These methods are now public so the main_loop_wrapper can call them.
    void handleEvents();
    void update(float dt); // Takes deltaTime as a parameter
    void render();
    void cleanup();
    
    // Emscripten-specific tick method that handles one frame
    void tick();
    
    // Getter for renderer (needed for Emscripten main loop)
    SDL_Renderer* getRenderer() const { return renderer; }

private:
    // State-specific Rendering Functions
    // Methods to render different game screens.
    void renderIntroScreen();
    void renderControlsScreen();
    void renderPausedScreen();
    void renderLevelCompletedScreen();


    // Game State Variables
    GameState currentGameState;
    bool running;
    bool isFullscreen;
    bool hasPlayedLevelCompletedSound;

    // SDL Resources (owned by Game)
    // These are raw pointers that will be initialized and destroyed by the Game class.
    SDL_Window* window;
    SDL_Renderer* renderer;
    int logicalWidth;
    int logicalHeight;

    // Game Components (managed using unique_ptr for automatic memory management)
    // std::unique_ptr ensures that memory is automatically freed when the Game object is destroyed.
    std::unique_ptr<Camera> camera;
    std::unique_ptr<Player> player;
    std::unique_ptr<Level> level;
    std::unique_ptr<TextureManager> textureManager;
    std::unique_ptr<TextRenderer> textRenderer;

    // Font storage
    TTF_Font* defaultFont;

    // UI Elements (buttons, text)
    // Rectangles to define the position and size of UI elements.
    SDL_Rect startButtonRect;
    SDL_Rect controlsButtonRect;
    SDL_Rect resumeButtonRect;

    // Rectangles for the new buttons
    SDL_Rect restartButtonRect;
    SDL_Rect homeButtonRect;

    // UI Textures
    // Textures for the button labels and other UI text.
    SDL_Texture* startButtonTex;
    SDL_Texture* controlsButtonTex;
    SDL_Texture* resumeButtonTex;
    SDL_Texture* pausedTextTex;
    SDL_Texture* levelCompletedTextTex;
    SDL_Color textColor;

    // Textures for the new buttons
    SDL_Texture* restartButtonTex;
    SDL_Texture* homeButtonTex;

    // Background textures for screens
    SDL_Texture* introBackgroundTex;
    SDL_Texture* controlsBackgroundTex;
    SDL_Texture* levelCompletedBackgroundTex;

    std::vector<std::string> controlsLines; // Text for controls screen

    // Game specific data
    SDL_Point initialBatSpawn;
    float autoScrollSpeedX;
    float backgroundParallaxFactorX;
    float backgroundParallaxFactorY;

    // Time tracking
    Uint64 lastFrameTime;
    float deltaTime;      // in seconds

    // Audio
    Mix_Chunk* sfx_bump;
    Mix_Chunk* sfx_victory;
    Mix_Music* bg_music;

    // For Mute/Unmute functionality
    bool isMusicMuted;      // Tracks if music is currently muted
    int normalMusicVolume;  // Stores the desired volume when not muted (e.g., MIX_MAX_VOLUME)
    
    // Flag to prevent double cleanup
    bool cleanupCalled = false;
};
