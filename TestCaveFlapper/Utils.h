#pragma once
#include <algorithm>
#include <iostream>
#include <SDL.h>     // for SDL_GetError()


// wrap debug-only code blocks with #ifdef DEBUG_MODE.
#ifdef _DEBUG
#define DEBUG_MODE 1
#endif

// clamp function
template <typename T>
T clamp(T val, T minVal, T maxVal) {
    return std::max(minVal, std::min(val, maxVal));
}


#define LOG_INFO(msg) std::cout << "[INFO] " << msg << std::endl;


#define LOG_ERROR(msg) \
    do { \
        std::cerr << "[ERROR] " << msg; \
        const char* sdlError = SDL_GetError(); \
        if (sdlError && *sdlError) {  \
            std::cerr << " SDL_Error: " << sdlError; \
            SDL_ClearError();  \
        } \
        std::cerr << std::endl; \
    } while (0)
