#pragma once
#include <SDL.h>
#include <vector>
#include "TextureManager.h"
// Forward declaration for Camera
class Camera;

// Define animation states
enum BatAnimState {
    BAT_IDLE,
    BAT_UP,
    BAT_DOWN,
    BAT_LEFT,
    BAT_RIGHT,
    BAT_DYING
};

class Player {
public:
    Player(int startX, int startY, int width, int height, int speed, SDL_Renderer* ren, TextureManager* texMan);
    ~Player();

    void handleInput(const Uint8* keyboardState);
    void update(float deltaTime);
    void render(SDL_Renderer* renderer, const Camera* camera);

    // Getters for player position and collision box
    SDL_Rect getPosition() const { return batDst; }
    void setPosition(int x, int y);
    SDL_Rect getCollisionRect() const { return batDst; }

    // Functions for death/respawn logic
    void startDying();
    bool isDying() const { return dying; } // Getter for the private 'dying' member
    void revive();

    bool isDeathAnimationFinished() const;

private:
    SDL_Rect batDst;
    SDL_Rect batSrc;

    float batSpeed;

    BatAnimState currentAnimState;
    BatAnimState prevAnimState;

    int currentFrame;
    float frameDelaySeconds;
    float animationTimeAccumulator; // Accumulates time for animation updates

    SDL_Texture* batForwardTex;
    SDL_Texture* batBackwardTex;
    SDL_Texture* batRightSideTex;
    SDL_Texture* batForwardDeathTex;

    TextureManager* textureManager;
    SDL_Renderer* renderer;

    bool dying;
    float deathAnimationTimeAccumulator; // Accumulates time for death animation
};