#include "TextureManager.h"
#include <SDL_image.h>
#include "Utils.h"

TextureManager::TextureManager(SDL_Renderer* ren) : renderer(ren) {
    if (!renderer) {
        LOG_ERROR("TextureManager initialized with a nullptr renderer.");
    }
}

TextureManager::~TextureManager() {
    clearTextures();
}

SDL_Texture* TextureManager::loadTexture(const std::filesystem::path& path) {
    // Convert the std::filesystem::path to a string representation for caching and IMG_Load.
    // std::string::string() will give the native path format (e.g., backslashes on Windows).
    std::string pathStr = path.string();

    // Check if texture is already cached
    if (textureCache.count(pathStr)) {
        return textureCache[pathStr];
    }

    // Load texture
    SDL_Surface* surf = IMG_Load(pathStr.c_str());
    if (!surf) {
        LOG_ERROR("IMG_Load failed for " << pathStr << ": " << IMG_GetError());
        return nullptr;
    }

    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf); // Surface is no longer needed after texture creation
    if (!tex) {
        LOG_ERROR("SDL_CreateTextureFromSurface failed for " << pathStr << ": " << SDL_GetError()); // Added SDL_GetError()
        return nullptr;
    }

    // Cache the new texture
    textureCache[pathStr] = tex;
    return tex;
}

void TextureManager::clearTextures() {
    for (auto const& [key, val] : textureCache) {
        if (val) {
            SDL_DestroyTexture(val);
        }
    }
    textureCache.clear();
}
