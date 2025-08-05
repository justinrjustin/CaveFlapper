#pragma once
#include <SDL.h>
#include <string>
#include <unordered_map>
#include <filesystem>
#include <iostream>

class TextureManager {
public:
    TextureManager(SDL_Renderer* renderer);
    ~TextureManager();

    // Loads a texture from file, caches it, and returns a pointer.
    // Returns nullptr on failure.
    SDL_Texture* loadTexture(const std::filesystem::path& path);

    // Clears all cached textures (called in destructor)
    void clearTextures();

private:
    SDL_Renderer* renderer;
    std::unordered_map<std::string, SDL_Texture*> textureCache;
};