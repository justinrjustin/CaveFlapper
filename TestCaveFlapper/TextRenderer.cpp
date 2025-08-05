#include "TextRenderer.h"
#include "Utils.h"
#include <sstream>
#include <SDL_image.h>

TextRenderer::TextRenderer(SDL_Renderer* ren) : renderer(ren) {
}

TextRenderer::~TextRenderer() {
    // Don't try to close fonts during shutdown to prevent crashes
    // Just clear the cache and let the system handle font cleanup
    fontCache.clear();
}

TTF_Font* TextRenderer::loadFont(const std::filesystem::path& path, int size) {
    std::stringstream ss;
    ss << path.string() << "_" << size;
    std::string cacheKey = ss.str();

    // Check if the font is already in the cache
    if (fontCache.count(cacheKey)) {
        return fontCache.at(cacheKey); // Use .at() for safe access to existing elements
    }

    // Font not found in cache, so load it
    TTF_Font* font = TTF_OpenFont(path.string().c_str(), size);
    if (!font) {
        LOG_ERROR("TTF_OpenFont failed for " << path.string() << ": " << TTF_GetError());
        return nullptr;
    }

    // Store the newly loaded font in the cache
    fontCache[cacheKey] = font;
    return font;
}

SDL_Texture* TextRenderer::renderText(const std::string& text, TTF_Font* font, SDL_Color color) {
    if (!font) {
        LOG_ERROR("Cannot render text: Font is null.");
        return nullptr;
    }

    // Changed back to TTF_RenderText_Blended for smoother text appearance
    SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), color);
    if (!surface) {
        LOG_ERROR("TTF_RenderText_Blended failed: " << TTF_GetError());
        return nullptr;
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        LOG_ERROR("SDL_CreateTextureFromSurface failed for text: '" << text << "' : " << SDL_GetError());
    }

    SDL_FreeSurface(surface); // Free the surface, as the texture now holds the data
    return texture;
}

int TextRenderer::getFontHeight(TTF_Font* font) {
    if (!font) {
        LOG_ERROR("Attempted to get height of a NULL font.");
        return 0;
    }
    return TTF_FontHeight(font);
}

void TextRenderer::clearFonts() {
    fontCache.clear();
}