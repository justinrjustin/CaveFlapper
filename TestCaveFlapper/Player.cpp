#include "Player.h"
#include "Camera.h"
#include "TextureManager.h"
#include "Utils.h"
#include <SDL_image.h>
#include "AssetPathUtil.h"
#include <iostream>

Player::Player(int startX, int startY, int width, int height, int speed, SDL_Renderer* ren, TextureManager* texMan) :
        batDst({startX, startY, width, height}),
        batSrc({0, 0, 32, 32}), // Source sprite is 32x32 for all bat animations
        batSpeed(static_cast<float>(speed * 60)), // Convert speed from "pixels per frame (at 60fps)" to "pixels per second"
        currentAnimState(BAT_IDLE),
        prevAnimState(BAT_IDLE),
        currentFrame(0),
        frameDelaySeconds(100.0f / 1000.0f), // 100ms converted to 0.1 seconds
        animationTimeAccumulator(0.0f), // Initialize accumulator
        textureManager(texMan),
        renderer(ren),
        dying(false),
        deathAnimationTimeAccumulator(0.0f) // Initialize accumulator
{
    // Load textures using the TextureManager and the asset path utility
    batForwardTex = textureManager->loadTexture(getAssetPath("bat_forward.png"));
    batBackwardTex = textureManager->loadTexture(getAssetPath("bat_backwards.png"));
    batRightSideTex = textureManager->loadTexture(getAssetPath("bat_right_side.png"));
    batForwardDeathTex = textureManager->loadTexture(getAssetPath("bat_forward_death.png"));

    if (!batForwardTex || !batBackwardTex || !batRightSideTex || !batForwardDeathTex) {
        LOG_ERROR("Failed to load one or more bat textures. Ensure paths are correct.");
    }
}

Player::~Player() {

}

void Player::handleInput(const Uint8* keyboardState) {
    if (dying) { // If dying, ignore input
        return;
    }

    bool up = keyboardState[SDL_SCANCODE_UP];
    bool down = keyboardState[SDL_SCANCODE_DOWN];
    bool left = keyboardState[SDL_SCANCODE_LEFT];
    bool right = keyboardState[SDL_SCANCODE_RIGHT];

    // Determine current animation state based on input
    if (up) currentAnimState = BAT_UP;
    else if (down) currentAnimState = BAT_DOWN;
    else if (left) currentAnimState = BAT_LEFT;
    else if (right) currentAnimState = BAT_RIGHT;
    else currentAnimState = BAT_IDLE;
}

void Player::update(float deltaTime) {

    if (dying) {
        // If dying, update death animation frames
        currentAnimState = BAT_DYING; // Ensure state is correct for rendering

        deathAnimationTimeAccumulator += deltaTime; // Accumulate time for death animation

        if (deathAnimationTimeAccumulator >= frameDelaySeconds) { // Use frameDelaySeconds for death animation
            currentFrame++;
            deathAnimationTimeAccumulator -= frameDelaySeconds; // Subtract the delay to avoid losing precision
        }

        // Check if death animation is finished
        if (currentFrame >= 4) { // 4 frames for death animation
            currentFrame = 3; // Hold on the last frame of death animation
            // The Game class will be responsible for calling revive() and resetting position.
            // This Player update just plays the anim.
        }
        batSrc.x = currentFrame * batSrc.w; // Set source rect for death animation
        return; // Stop further movement or regular animation logic if dying
    }

    // Regular movement and animation for living player
    // Update bat's WORLD position based on input (determined by handleInput)
    // Scale movement by deltaTime
    if (currentAnimState == BAT_UP) batDst.y -= static_cast<int>(batSpeed * deltaTime);
    else if (currentAnimState == BAT_DOWN) batDst.y += static_cast<int>(batSpeed * deltaTime);
    else if (currentAnimState == BAT_LEFT) batDst.x -= static_cast<int>(batSpeed * deltaTime);
    else if (currentAnimState == BAT_RIGHT) batDst.x += static_cast<int>(batSpeed * deltaTime);

    // Update animation frame for living states
    if (currentAnimState != prevAnimState) {
        currentFrame = 0;
        animationTimeAccumulator = 0.0f; // Reset accumulator for new animation state
        prevAnimState = currentAnimState;
    }

    animationTimeAccumulator += deltaTime; // Accumulate time for current animation

    if (animationTimeAccumulator >= frameDelaySeconds) { // Use frameDelaySeconds
        int maxF = 0;
        switch (currentAnimState) {
            case BAT_IDLE:    maxF = 3; break;
            case BAT_UP:
            case BAT_DOWN:    maxF = 4; break;
            case BAT_LEFT:
            case BAT_RIGHT:   maxF = 3; break;
            case BAT_DYING:   maxF = 4; break; // This case shouldn't be reached if 'dying' is true and handled above
        }
        currentFrame = (currentFrame + 1) % maxF;
        animationTimeAccumulator -= frameDelaySeconds; // Subtract to maintain accurate remaining time
    }
    batSrc.x = currentFrame * batSrc.w; // frames are horizontally arranged
}

void Player::render(SDL_Renderer* renderer, const Camera* camera) {
    SDL_Texture* currentBatTex = nullptr;
    SDL_RendererFlip flip = SDL_FLIP_NONE;

    if (dying) {
        currentBatTex = batForwardDeathTex;
        flip = SDL_FLIP_NONE; // Just in case to change death animation
    } else {
        switch (currentAnimState) {
            case BAT_IDLE:
            case BAT_DOWN:
                currentBatTex = batForwardTex;
                break;
            case BAT_UP:
                currentBatTex = batBackwardTex;
                break;
            case BAT_LEFT:
                currentBatTex = batRightSideTex;
                flip = SDL_FLIP_HORIZONTAL;
                break;
            case BAT_RIGHT:
                currentBatTex = batRightSideTex;
                flip = SDL_FLIP_NONE;
                break;
            case BAT_DYING: // Fallback, should be handled by 'dying' flag
                currentBatTex = batForwardDeathTex;
                break;
        }
    }

    if (currentBatTex) {
        // Convert world position to screen position using the camera
        SDL_Rect batRenderDst = camera->worldToScreen(batDst);
        SDL_RenderCopyEx(renderer, currentBatTex, &batSrc, &batRenderDst, 0, nullptr, flip);
    }
}

void Player::setPosition(int x, int y) {
    batDst.x = x;
    batDst.y = y;
}

void Player::startDying() {
    if (!dying) {
        dying = true;
        currentAnimState = BAT_DYING;
        currentFrame = 0;
        deathAnimationTimeAccumulator = 0.0f; // Reset accumulator for death anim
    }
}

void Player::revive() {
    dying = false;
    currentAnimState = BAT_IDLE; // Reset to idle state
    currentFrame = 0; // Reset animation frame
    animationTimeAccumulator = 0.0f; // Reset for regular animations
    deathAnimationTimeAccumulator = 0.0f; // Reset for death animations
}

bool Player::isDeathAnimationFinished() const {
    return dying && currentFrame >= 3;
}