#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <string>
#include <unordered_map>
#include <filesystem>
#include <iostream>

class TextRenderer {
public:
    TextRenderer(SDL_Renderer* renderer);
    ~TextRenderer();

    // Loads a font, caches it, and returns a pointer.
    TTF_Font* loadFont(const std::filesystem::path& path, int size);

    // Renders text to a new SDL_Texture. The caller is responsible for destroying the returned texture.
    SDL_Texture* renderText(const std::string& text, TTF_Font* font, SDL_Color color);

    // Gets font height
    int getFontHeight(TTF_Font* font);

    // Clears all cached fonts (called in destructor)
    void clearFonts();

private:
    SDL_Renderer* renderer;
    // Key: font_path + "_" + size
    std::unordered_map<std::string, TTF_Font*> fontCache;
};