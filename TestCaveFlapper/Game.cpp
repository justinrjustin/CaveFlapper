#include "Game.h"
#include "Camera.h"
#include "Player.h"
#include "Level.h"
#include "TextureManager.h"
#include "TextRenderer.h"
#include "Utils.h"
#include "Collision.h"
#include "AssetPathUtil.h"

#include <SDL_image.h>
#include <SDL_ttf.h>
#include <iostream>
#include <algorithm>

Game::Game(int logicalW, int logicalH) :
    currentGameState(INTRO),
    running(false),
    isFullscreen(false),
    window(nullptr),
    renderer(nullptr),
    logicalWidth(logicalW),
    logicalHeight(logicalH),
    startButtonTex(nullptr),
    controlsButtonTex(nullptr),
    resumeButtonTex(nullptr),
    pausedTextTex(nullptr),
    levelCompletedTextTex(nullptr),
    restartButtonTex(nullptr),
    homeButtonTex(nullptr),
    introBackgroundTex(nullptr),
    controlsBackgroundTex(nullptr),
    levelCompletedBackgroundTex(nullptr),
    textColor({255, 255, 255, 255}), // White
    initialBatSpawn({64, 450}),
    autoScrollSpeedX(100.0f),
    backgroundParallaxFactorX(0.5f),
    backgroundParallaxFactorY(0.5f),
    sfx_bump(nullptr),
    sfx_victory(nullptr),
    bg_music(nullptr),
    hasPlayedLevelCompletedSound(false),
    isMusicMuted(false),
    normalMusicVolume(MIX_MAX_VOLUME),
    defaultFont(nullptr)
{
    controlsLines = {
        "HOW TO PLAY:",
        "AVOID CAVE WALLS TO REACH THE CAVE PORTAL",
        "ARROW KEYS TO MOVE",
        "P: PAUSE/RESUME",
        "M: MUTE/UNMUTE MUSIC"
    };
}

Game::~Game() {
    cleanup(); // Call cleanup in destructor
}

bool Game::init() {
    // Emscripten-specific init that uses the already-set logicalWidth and logicalHeight
    return init("Cave Flapper", logicalWidth, logicalHeight);
}

bool Game::init(const std::string& title, int width, int height) {
    logicalWidth = width;
    logicalHeight = height;

    // SDL is already initialized in main.cpp, so we don't need to initialize it again here
    // This prevents the double initialization that causes main loop timing issues

    // Initialize SDL_image (for loading PNGs, etc.)
    int imgFlags = IMG_INIT_PNG;
    if (!(IMG_Init(imgFlags) & imgFlags)) {
        LOG_ERROR("SDL_image could not initialize! IMG_Error: " << IMG_GetError());
        return false;
    }

    // 2. Create window & renderer (existing code)
    window = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, logicalWidth,
                                  logicalHeight, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        LOG_ERROR("SDL_CreateWindow failed: " << SDL_GetError());
        IMG_Quit(); // Quit SDL_image if window creation fails
        return false;
    }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        LOG_ERROR("SDL_CreateRenderer failed: " << SDL_GetError());
        SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }
    
    #ifdef __EMSCRIPTEN__
    std::cout << "Renderer created successfully for Emscripten" << std::endl;
    #endif
    SDL_RenderSetLogicalSize(renderer, logicalWidth, logicalHeight);

    // 3. Initialize SDL_mixer
    int mixFlags = MIX_INIT_OGG; // We only need OGG support for now
    if (mixFlags != (Mix_Init(mixFlags) & mixFlags)) {
        LOG_ERROR("Mix_Init: Failed to init required ogg support! " << Mix_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    // 4. Open the audio device
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) < 0) {
        LOG_ERROR("Mix_OpenAudio failed: " << Mix_GetError());
        Mix_Quit(); // Quit SDL_mixer if Mix_OpenAudio fails
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    // Initialize time tracking for frame-rate independence
    lastFrameTime = SDL_GetPerformanceCounter();

    // Initialize SDL_ttf before creating TextRenderer
    if (TTF_Init() == -1) {
        LOG_ERROR("SDL_ttf could not initialize! SDL_ttf Error: " << TTF_GetError());
        Mix_CloseAudio(); // Close audio device if TTF_Init fails
        Mix_Quit();
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    // Initialize managers/components
    textureManager = std::make_unique<TextureManager>(renderer);
    textRenderer = std::make_unique<TextRenderer>(renderer);

    // Load background textures (existing code)
    introBackgroundTex = textureManager->loadTexture(getAssetPath("map_levels/map_assets/CaveImages/cavelvl3-4.png"));
    controlsBackgroundTex = textureManager->loadTexture(getAssetPath("map_levels/map_assets/CaveImages/cavelvl2-4.png"));
    levelCompletedBackgroundTex = textureManager->loadTexture(getAssetPath("map_levels/map_assets/CaveImages/cavelvl3-3.png"));

    if (!introBackgroundTex || !controlsBackgroundTex || !levelCompletedBackgroundTex) {
        LOG_ERROR("Failed to load one or more background images.");
        // Perform comprehensive cleanup on failure
        TTF_Quit();
        Mix_CloseAudio(); Mix_Quit();
        SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    // Load the default font ONCE and store it in the member variable
    defaultFont = textRenderer->loadFont(getAssetPath("Pixeled.ttf"), 24);
    if (!defaultFont) {
        LOG_ERROR("Failed to load default font Pixeled.ttf");
        // Perform comprehensive cleanup on failure
        TTF_Quit();
        Mix_CloseAudio(); Mix_Quit();
        SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    // 5. Load your sound effects
    sfx_bump = Mix_LoadWAV(getAssetPath("map_levels/sfx_bump.ogg").string().c_str());
    if (!sfx_bump) {
        LOG_ERROR("Failed to load sfx_bump.ogg: " << Mix_GetError());
        // Clean up on failure
        TTF_Quit();
        Mix_CloseAudio(); Mix_Quit();
        SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    sfx_victory = Mix_LoadWAV(getAssetPath("map_levels/victory.wav").string().c_str());
    if (!sfx_victory) {
        LOG_ERROR("Failed to load victory.wav: " << Mix_GetError());
        // Clean up on failure
        TTF_Quit();
        Mix_CloseAudio(); Mix_Quit();
        SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    // Load Background Music
    bg_music = Mix_LoadMUS(getAssetPath("map_levels/Near_and_Far.ogg").string().c_str());
    if (!bg_music) {
        LOG_ERROR("Failed to load Near_and_Far.ogg: " << Mix_GetError());
        // Clean up on failure
        TTF_Quit();
        Mix_CloseAudio(); Mix_Quit();
        SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    // Start playing background music (loops indefinitely)
    if (bg_music) {
        Mix_PlayMusic(bg_music, -1); // -1 means loop indefinitely
    }

    // Load game level
    level = std::make_unique<Level>();
    if (!level->load(getAssetPath("map_levels/map_assets/level1_map.tmx"), renderer, textureManager.get())) {
        LOG_ERROR("Failed to load level map");
        // Clean up on failure
        TTF_Quit();
        Mix_CloseAudio(); Mix_Quit();
        SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    // Create player
    player = std::make_unique<Player>(initialBatSpawn.x, initialBatSpawn.y, 64, 64, 8, renderer, textureManager.get());

    // Camera setup
    camera = std::make_unique<Camera>(logicalWidth, logicalHeight, level->getMapWidthPixels(), level->getMapHeightPixels());
    camera->x = std::max(0, player->getPosition().x + player->getCollisionRect().w / 2 - logicalWidth / 2);
    camera->y = player->getPosition().y + player->getCollisionRect().h / 2 - logicalHeight / 2;
    camera->clamp();

    // UI button rectangles and textures initialization
    startButtonRect = {logicalWidth / 2 - 100, logicalHeight / 2 - 50, 200, 50};
    controlsButtonRect = {logicalWidth / 2 - 100, logicalHeight / 2 + 20, 200, 50};

    // Use defaultFont for rendering text
    startButtonTex = textRenderer->renderText("START GAME", defaultFont, textColor);
    controlsButtonTex = textRenderer->renderText("HOW TO PLAY", defaultFont, textColor);

    if (!startButtonTex || !controlsButtonTex) {
        LOG_ERROR("Failed to create Intro screen button textures.");
        // Perform comprehensive cleanup on failure
        TTF_Quit();
        Mix_CloseAudio(); Mix_Quit();
        SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    // Pause Screen Buttons
    resumeButtonRect = {logicalWidth / 2 - 100, logicalHeight / 2 - 25, 200, 50};
    restartButtonRect = {logicalWidth / 2 - 100, logicalHeight / 2 + 45, 200, 50};
    homeButtonRect = {logicalWidth / 2 - 100, logicalHeight / 2 + 115, 200, 50};

    // Use defaultFont for rendering text
    resumeButtonTex = textRenderer->renderText("RESUME", defaultFont, textColor);
    restartButtonTex = textRenderer->renderText("RESTART", defaultFont, textColor);
    homeButtonTex = textRenderer->renderText("HOME SCREEN", defaultFont, textColor);
    pausedTextTex = textRenderer->renderText("PAUSED", defaultFont, textColor);
    levelCompletedTextTex = textRenderer->renderText("NICE! I GUESS YOU COULD SAY... \"I WINGED IT!\"", defaultFont, textColor);

    if (!resumeButtonTex || !restartButtonTex || !homeButtonTex || !pausedTextTex || !levelCompletedTextTex) {
        LOG_ERROR("Failed to create Pause/Level Completed screen textures.");
        // Perform comprehensive cleanup on failure
        TTF_Quit();
        Mix_CloseAudio(); Mix_Quit();
        SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window);
        IMG_Quit();
        return false;
    }

    running = true;
    return true;
}

void Game::run() {
    while (running) {
        // Calculate Delta Time
        Uint64 currentFrameTime = SDL_GetPerformanceCounter();
        deltaTime = (float)(currentFrameTime - lastFrameTime) / (float)SDL_GetPerformanceFrequency();
        lastFrameTime = currentFrameTime;

        handleEvents();
        if (!running) {
            break;
        }

        update(deltaTime);
        render();
    }
}

void Game::handleEvents() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            running = false;
        }
        if (e.type == SDL_KEYDOWN) {
            switch (e.key.keysym.sym) {

                case SDLK_p:
                    if (currentGameState == GAME) {
                        currentGameState = PAUSED;
                    } else if (currentGameState == PAUSED) {
                        currentGameState = GAME;
                    }
                    break;
                case SDLK_m:
                    if (isMusicMuted) {
                        Mix_VolumeMusic(normalMusicVolume);
                        isMusicMuted = false;
                    } else {
                        Mix_VolumeMusic(0);
                        isMusicMuted = true;
                    }
                    break;
                case SDLK_SPACE:
                {
                    GameState stateBeforeSpacePress = currentGameState;
                    if (currentGameState == CONTROLS || currentGameState == LEVEL_COMPLETED || currentGameState == DYING) {
                        currentGameState = INTRO;
                        player->setPosition(initialBatSpawn.x, initialBatSpawn.y);
                        player->revive();
                        camera->x = std::max(0, player->getPosition().x + player->getCollisionRect().w / 2 - logicalWidth / 2);
                        camera->y = player->getPosition().y + player->getCollisionRect().h / 2 - logicalHeight / 2;
                        camera->clamp();

                        if (stateBeforeSpacePress == LEVEL_COMPLETED) {
                            if (Mix_PausedMusic()) {
                                Mix_ResumeMusic();
                            } else if (!Mix_PlayingMusic() && bg_music && !isMusicMuted) {
                                Mix_PlayMusic(bg_music, -1);
                            }
                        }
                        if (stateBeforeSpacePress == LEVEL_COMPLETED) {
                            hasPlayedLevelCompletedSound = false;
                        }
                    }
                    break;
                }
                default:
                    break;
            }
        }
        if (e.type == SDL_MOUSEBUTTONDOWN) {
            if (e.button.button == SDL_BUTTON_LEFT) {
                int mouseX, mouseY;
                SDL_GetMouseState(&mouseX, &mouseY);
                float logicalMouseX, logicalMouseY;
                SDL_RenderWindowToLogical(renderer, mouseX, mouseY, &logicalMouseX, &logicalMouseY);
                int adjustedMouseX = static_cast<int>(logicalMouseX);
                int adjustedMouseY = static_cast<int>(logicalMouseY);

                if (currentGameState == INTRO) {
                    if (adjustedMouseX >= startButtonRect.x && adjustedMouseX <= startButtonRect.x + startButtonRect.w &&
                        adjustedMouseY >= startButtonRect.y && adjustedMouseY <= startButtonRect.y + startButtonRect.h) {
                        currentGameState = GAME;
                        player->setPosition(initialBatSpawn.x, initialBatSpawn.y);
                        player->revive();
                        camera->x = std::max(0, player->getPosition().x + player->getCollisionRect().w / 2 - logicalWidth / 2);
                        camera->y = player->getPosition().y + player->getCollisionRect().h / 2 - logicalHeight / 2;
                        camera->clamp();
                    }
                    if (adjustedMouseX >= controlsButtonRect.x && adjustedMouseX <= controlsButtonRect.x + controlsButtonRect.w &&
                        adjustedMouseY >= controlsButtonRect.y && adjustedMouseY <= controlsButtonRect.y + controlsButtonRect.h) {
                        currentGameState = CONTROLS;
                    }
                } else if (currentGameState == PAUSED) {
                    if (adjustedMouseX >= resumeButtonRect.x && adjustedMouseX <= resumeButtonRect.x + resumeButtonRect.w &&
                        adjustedMouseY >= resumeButtonRect.y && adjustedMouseY <= resumeButtonRect.y + resumeButtonRect.h) {
                        currentGameState = GAME;
                    }
                    if (adjustedMouseX >= restartButtonRect.x && adjustedMouseX <= restartButtonRect.x + restartButtonRect.w &&
                        adjustedMouseY >= restartButtonRect.y && adjustedMouseY <= restartButtonRect.y + restartButtonRect.h) {
                        currentGameState = GAME;
                        player->setPosition(initialBatSpawn.x, initialBatSpawn.y);
                        player->revive();
                        camera->x = std::max(0, player->getPosition().x + player->getCollisionRect().w / 2 - logicalWidth / 2);
                        camera->y = player->getPosition().y + player->getCollisionRect().h / 2 - logicalHeight / 2;
                        camera->clamp();
                    }
                    if (adjustedMouseX >= homeButtonRect.x && adjustedMouseX <= homeButtonRect.x + homeButtonRect.w &&
                        adjustedMouseY >= homeButtonRect.y && adjustedMouseY <= homeButtonRect.y + homeButtonRect.h) {
                        currentGameState = INTRO;
                        player->setPosition(initialBatSpawn.x, initialBatSpawn.y);
                        player->revive();
                        camera->x = std::max(0, player->getPosition().x + player->getCollisionRect().w / 2 - logicalWidth / 2);
                        camera->y = player->getPosition().y + player->getCollisionRect().h / 2 - logicalHeight / 2;
                        camera->clamp();
                    }
                }
            }
        }
    }
}

void Game::update(float dt) {
    GameState prevState = currentGameState;

    switch (currentGameState) {
        case INTRO:
            break;

        case GAME:
        {
            const Uint8 *ks = SDL_GetKeyboardState(NULL);
            player->handleInput(ks);
            SDL_Rect prevPlayerRect = player->getCollisionRect();
            player->update(dt);
            SDL_Rect desiredPlayerRect = player->getCollisionRect();
            int finalPlayerX = desiredPlayerRect.x;
            int finalPlayerY = desiredPlayerRect.y;

            SDL_Rect testRectX = {desiredPlayerRect.x, prevPlayerRect.y, desiredPlayerRect.w, desiredPlayerRect.h};
            for (const auto &wallRect: level->getNoDamageWalls()) {
                if (SDL_HasIntersection(&testRectX, &wallRect)) {
                    finalPlayerX = prevPlayerRect.x;
                    break;
                }
            }
            SDL_Rect testRectY = {finalPlayerX, desiredPlayerRect.y, desiredPlayerRect.w, desiredPlayerRect.h};
            for (const auto &wallRect: level->getNoDamageWalls()) {
                if (SDL_HasIntersection(&testRectY, &wallRect)) {
                    finalPlayerY = prevPlayerRect.y;
                    break;
                }
            }
            player->setPosition(finalPlayerX, finalPlayerY);
            SDL_Rect currentPlayerRect = player->getCollisionRect();

            for (const auto &deathPoly : level->getDeathWalls()) {
                if (SDL_HasIntersection(&currentPlayerRect, &deathPoly.aabb)) {
                    bool collidedWithDeathObject = false;
                    if (!deathPoly.worldPoints.empty()) {
                        if (checkRectPolygonCollision(currentPlayerRect, deathPoly.worldPoints)) {
                            collidedWithDeathObject = true;
                        }
                    } else {
                        collidedWithDeathObject = true;
                    }
                    if (collidedWithDeathObject) {
                        if (!player->isDying()) {
                            if (sfx_bump) {
                                Mix_PlayChannel(-1, sfx_bump, 0);
                            } else {
                                LOG_ERROR("sfx_bump is NULL, cannot play sound!");
                            }
                            player->startDying();
                            currentGameState = DYING;
                        }
                        break;
                    }
                }
            }
            if (currentGameState == DYING) break;

            for (const auto &endRect: level->getEndOfLevelObjects()) {
                if (SDL_HasIntersection(&currentPlayerRect, &endRect)) {
                    currentGameState = LEVEL_COMPLETED;
                    break;
                }
            }
            if (currentGameState == LEVEL_COMPLETED && prevState != LEVEL_COMPLETED) {
                if (sfx_victory) {
                    Mix_PlayChannel(-1, sfx_victory, 0);
                    hasPlayedLevelCompletedSound = true;
                } else {
                    LOG_ERROR("sfx_victory is NULL, cannot play sound!");
                }
                if (Mix_PlayingMusic()) {
                    Mix_PauseMusic();
                }
                break;
            }

            float x_movement = autoScrollSpeedX * dt;
            camera->x += x_movement;

            const int CAMERA_DEAD_ZONE_Y = 100;
            int playerCenterY = player->getPosition().y + player->getCollisionRect().h / 2;
            int cameraCenterY = camera->y + logicalHeight / 2;

            if (playerCenterY < cameraCenterY - CAMERA_DEAD_ZONE_Y) {
                camera->y = playerCenterY - (logicalHeight / 2 - CAMERA_DEAD_ZONE_Y);
            } else if (playerCenterY > cameraCenterY + CAMERA_DEAD_ZONE_Y) {
                camera->y = playerCenterY - (logicalHeight / 2 + CAMERA_DEAD_ZONE_Y);
            }
            if (player->getPosition().x < camera->x) {
                player->setPosition(camera->x, player->getPosition().y);
            }
            camera->clamp();
            break;
        }

        case PAUSED:
            break;

        case CONTROLS:
            break;

        case LEVEL_COMPLETED:
            break;

        case DYING:
        {
            player->update(dt);
            if (player->isDeathAnimationFinished()) {
                player->revive();
                player->setPosition(initialBatSpawn.x, initialBatSpawn.y);
                camera->x = std::max(0, player->getPosition().x + player->getCollisionRect().w / 2 - logicalWidth / 2);
                camera->y = player->getPosition().y + player->getCollisionRect().h / 2 - logicalHeight / 2;
                camera->clamp();
                currentGameState = GAME;
                hasPlayedLevelCompletedSound = false;

                if (Mix_PausedMusic()) {
                    Mix_ResumeMusic();
                } else if (!Mix_PlayingMusic() && bg_music) {
                    Mix_PlayMusic(bg_music, -1);
                }
            }
            break;
        }

        default:
            break;
    }
}

void Game::render() {

    
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    if (currentGameState == INTRO) {
        renderIntroScreen();
    } else if (currentGameState == GAME || currentGameState == PAUSED || currentGameState == DYING) {
        level->render(renderer, camera.get(), backgroundParallaxFactorX, backgroundParallaxFactorY);
        player->render(renderer, camera.get());

#ifdef DEBUG_MODE
        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        for (const auto& rect : level->getNoDamageWalls()) {
            SDL_Rect screenRect = camera->worldToScreen(rect);
            SDL_RenderDrawRect(renderer, &screenRect);
        }

        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
        for (const auto& poly : level->getDeathWalls()) {
            float currentParallaxFactorX = 1.0f;
            float currentParallaxFactorY = 1.0f;
            int verticalDisplayOffset = 0;
            SDL_Rect screenAABB;
            screenAABB.x = static_cast<int>(poly.aabb.x - (camera->x * currentParallaxFactorX));
            screenAABB.y = static_cast<int>(poly.aabb.y - (camera->y * currentParallaxFactorY)) + verticalDisplayOffset;
            screenAABB.w = poly.aabb.w;
            screenAABB.h = poly.aabb.h;
            SDL_RenderDrawRect(renderer, &screenAABB);

            if (!poly.worldPoints.empty()) {
                for (size_t i = 0; i < poly.worldPoints.size(); ++i) {
                    const SDL_Point& p1 = poly.worldPoints[i];
                    const SDL_Point& p2 = poly.worldPoints[(i + 1) % poly.worldPoints.size()];
                    SDL_Point screenP1;
                    screenP1.x = static_cast<int>(p1.x - (camera->x * currentParallaxFactorX));
                    screenP1.y = static_cast<int>(p1.y - (camera->y * currentParallaxFactorY)) + verticalDisplayOffset;
                    SDL_Point screenP2;
                    screenP2.x = static_cast<int>(p2.x - (camera->x * currentParallaxFactorX));
                    screenP2.y = static_cast<int>(p2.y - (camera->y * currentParallaxFactorY)) + verticalDisplayOffset;
                    SDL_RenderDrawLine(renderer, screenP1.x, screenP1.y, screenP2.x, screenP2.y);
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
        for (const auto& rect : level->getEndOfLevelObjects()) {
            SDL_Rect screenRect = camera->worldToScreen(rect);
            SDL_RenderDrawRect(renderer, &screenRect);
        }

        SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255);
        SDL_Rect playerCollisionScreenRect = camera->worldToScreen(player->getCollisionRect());
        SDL_RenderDrawRect(renderer, &playerCollisionScreenRect);

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
#endif

        if (currentGameState == PAUSED) {
            renderPausedScreen();
        }

    } else if (currentGameState == CONTROLS) {
        renderControlsScreen();
    } else if (currentGameState == LEVEL_COMPLETED) {
        renderLevelCompletedScreen();
    }

    SDL_RenderPresent(renderer);
}

void Game::renderIntroScreen() {
    if (introBackgroundTex) {
        SDL_RenderCopy(renderer, introBackgroundTex, nullptr, nullptr);
    } else {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
    }

    SDL_Texture* titleTex = textRenderer->renderText("CAVE FLAPPER", defaultFont, textColor);
    if (titleTex) {
        int texW, texH;
        SDL_QueryTexture(titleTex, nullptr, nullptr, &texW, &texH);
        SDL_Rect titleDst = {logicalWidth / 2 - texW / 2, logicalHeight / 4 - texH / 2, texW, texH};
        SDL_RenderCopy(renderer, titleTex, nullptr, &titleDst);
        SDL_DestroyTexture(titleTex);
    }

    if (startButtonTex) {
        int texW, texH;
        SDL_QueryTexture(startButtonTex, nullptr, nullptr, &texW, &texH);
        SDL_Rect textDst = {startButtonRect.x + (startButtonRect.w - texW) / 2,
                                  startButtonRect.y + (startButtonRect.h - texH) / 2, texW, texH};
        SDL_RenderCopy(renderer, startButtonTex, nullptr, &textDst);
    }

    if (controlsButtonTex) {
        int texW, texH;
        SDL_QueryTexture(controlsButtonTex, nullptr, nullptr, &texW, &texH);
        SDL_Rect textDst = {controlsButtonRect.x + (controlsButtonRect.w - texW) / 2,
                                  controlsButtonRect.y + (controlsButtonRect.h - texH) / 2, texW, texH};
        SDL_RenderCopy(renderer, controlsButtonTex, nullptr, &textDst);
    }
}


void Game::renderControlsScreen() {
    if (controlsBackgroundTex) {
        SDL_RenderCopy(renderer, controlsBackgroundTex, nullptr, nullptr);
    } else {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
    }

    int yPos = logicalHeight / 4;
    for (const auto& line : controlsLines) {
        SDL_Texture* lineTex = textRenderer->renderText(line, defaultFont, textColor);
        if (lineTex) {
            int texW, texH;
            SDL_QueryTexture(lineTex, nullptr, nullptr, &texW, &texH);
            SDL_Rect dstRect = {logicalWidth / 2 - texW / 2, yPos, texW, texH};
            SDL_RenderCopy(renderer, lineTex, nullptr, &dstRect);
            yPos += texH + 10;
            SDL_DestroyTexture(lineTex);
        }
    }
    
    // Add "Press SPACE to return" message
    SDL_Texture* spaceTex = textRenderer->renderText("PRESS SPACE TO RETURN", defaultFont, textColor);
    if (spaceTex) {
        int texW, texH;
        SDL_QueryTexture(spaceTex, nullptr, nullptr, &texW, &texH);
        SDL_Rect dstRect = {logicalWidth / 2 - texW / 2, logicalHeight * 3 / 4, texW, texH};
        SDL_RenderCopy(renderer, spaceTex, nullptr, &dstRect);
        SDL_DestroyTexture(spaceTex);
    }
}


void Game::renderPausedScreen() {
    // Dim the background
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150); // Semi-transparent black
    SDL_Rect screenRect = {0, 0, logicalWidth, logicalHeight};
    SDL_RenderFillRect(renderer, &screenRect);

    if (pausedTextTex) {
        int texW, texH;
        SDL_QueryTexture(pausedTextTex, nullptr, nullptr, &texW, &texH);
        SDL_Rect dstRect = {logicalWidth / 2 - texW / 2, logicalHeight / 4 - texH / 2, texW, texH};
        SDL_RenderCopy(renderer, pausedTextTex, nullptr, &dstRect);
    }

    // Buttons
    if (resumeButtonTex) {
        int texW, texH;
        SDL_QueryTexture(resumeButtonTex, nullptr, nullptr, &texW, &texH);
        SDL_Rect textDst = {resumeButtonRect.x + (resumeButtonRect.w - texW) / 2,
                                  resumeButtonRect.y + (resumeButtonRect.h - texH) / 2, texW, texH};
        SDL_RenderCopy(renderer, resumeButtonTex, nullptr, &textDst);
    }
    if (restartButtonTex) {
        int texW, texH;
        SDL_QueryTexture(restartButtonTex, nullptr, nullptr, &texW, &texH);
        SDL_Rect textDst = {restartButtonRect.x + (restartButtonRect.w - texW) / 2,
                                  restartButtonRect.y + (restartButtonRect.h - texH) / 2, texW, texH};
        SDL_RenderCopy(renderer, restartButtonTex, nullptr, &textDst);
    }
    if (homeButtonTex) {
        int texW, texH;
        SDL_QueryTexture(homeButtonTex, nullptr, nullptr, &texW, &texH);
        SDL_Rect textDst = {homeButtonRect.x + (homeButtonRect.w - texW) / 2,
                                  homeButtonRect.y + (homeButtonRect.h - texH) / 2, texW, texH};
        SDL_RenderCopy(renderer, homeButtonTex, nullptr, &textDst);
    }
}


void Game::renderLevelCompletedScreen() {
    if (levelCompletedBackgroundTex) {
        SDL_RenderCopy(renderer, levelCompletedBackgroundTex, nullptr, nullptr);
    } else {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
    }
    if (levelCompletedTextTex) {
        int texW, texH;
        SDL_QueryTexture(levelCompletedTextTex, nullptr, nullptr, &texW, &texH);
        SDL_Rect dstRect = {logicalWidth / 2 - texW / 2, logicalHeight / 4 - texH / 2, texW, texH};
        SDL_RenderCopy(renderer, levelCompletedTextTex, nullptr, &dstRect);
    }
    // "Press SPACE to continue" message
    // Note: This text texture is created and destroyed in this function.
    SDL_Texture* spaceTex = textRenderer->renderText("PRESS SPACE TO RETURN TO HOME SCREEN", defaultFont, textColor);
    if (spaceTex) {
        int texW, texH;
        SDL_QueryTexture(spaceTex, nullptr, nullptr, &texW, &texH);
        SDL_Rect dstRect = {logicalWidth / 2 - texW / 2, logicalHeight / 2 - texH / 2 + 50, texW, texH};
        SDL_RenderCopy(renderer, spaceTex, nullptr, &dstRect);
        SDL_DestroyTexture(spaceTex);
    }
}





void Game::tick() {
    // Calculate delta time
    Uint64 currentFrameTime = SDL_GetPerformanceCounter();
    deltaTime = (float)(currentFrameTime - lastFrameTime) / (float)SDL_GetPerformanceFrequency();
    lastFrameTime = currentFrameTime;
    
    // Handle events, update, and render
    handleEvents();
    update(deltaTime);
    render();
}

// To close macOS.app without errors 
void Game::cleanup() {
    // Prevent double cleanup
    if (cleanupCalled) {
        return;
    }
    cleanupCalled = true;
    
    // Destroy textures first
    if (startButtonTex) {
        SDL_DestroyTexture(startButtonTex);
        startButtonTex = nullptr;
    }
    if (controlsButtonTex) {
        SDL_DestroyTexture(controlsButtonTex);
        controlsButtonTex = nullptr;
    }
    if (resumeButtonTex) {
        SDL_DestroyTexture(resumeButtonTex);
        resumeButtonTex = nullptr;
    }
    if (restartButtonTex) {
        SDL_DestroyTexture(restartButtonTex);
        restartButtonTex = nullptr;
    }
    if (homeButtonTex) {
        SDL_DestroyTexture(homeButtonTex);
        homeButtonTex = nullptr;
    }
    if (pausedTextTex) {
        SDL_DestroyTexture(pausedTextTex);
        pausedTextTex = nullptr;
    }
    if (levelCompletedTextTex) {
        SDL_DestroyTexture(levelCompletedTextTex);
        levelCompletedTextTex = nullptr;
    }
    if (introBackgroundTex) {
        SDL_DestroyTexture(introBackgroundTex);
        introBackgroundTex = nullptr;
    }
    if (controlsBackgroundTex) {
        SDL_DestroyTexture(controlsBackgroundTex);
        controlsBackgroundTex = nullptr;
    }
    if (levelCompletedBackgroundTex) {
        SDL_DestroyTexture(levelCompletedBackgroundTex);
        levelCompletedBackgroundTex = nullptr;
    }

    // Free the sound effects and music
    if (sfx_bump) {
        Mix_FreeChunk(sfx_bump);
        sfx_bump = nullptr;
    }
    if (sfx_victory) {
        Mix_FreeChunk(sfx_victory);
        sfx_victory = nullptr;
    }
    if (bg_music) {
        Mix_FreeMusic(bg_music);
        bg_music = nullptr;
    }
    
    // Don't manually close fonts - let the system handle cleanup
    // This prevents double-free errors that cause crashes
    defaultFont = nullptr; // Just set to null, don't close

    // Destroy TextRenderer before any SDL subsystems are shut down
    // This prevents the TextRenderer destructor from accessing fonts after TTF_Quit()
    textRenderer.reset();

    // Quit the SDL subsystems
    Mix_CloseAudio();
    Mix_Quit();
    IMG_Quit();
    TTF_Quit();

    // Clean up window and renderer
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
}
