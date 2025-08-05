
#pragma once
#include <SDL.h>

class Camera {
public:
    // Public members to hold the camera's precise position and dimensions
    float x; // Camera's X position in world coordinates (float for smooth scrolling)
    float y; // Camera's Y position in world coordinates
    int w;   // Camera's width
    int h;   // Camera's height


    Camera(int logicalWidth, int logicalHeight, int mapW, int mapH);

    // Method to clamp the camera's position within map boundaries
    void clamp();

    // Getter to provide an SDL_Rect representation of the camera's view
    // Used primarily for rendering functions that expect integer coordinates.
    SDL_Rect getViewRect() const {
        return {static_cast<int>(x), static_cast<int>(y), w, h}; // Cast float to int for SDL_Rect
    }

    /* World to Screen coordinate conversion methods
       These use the float 'x' and 'y' members for calculations,
       then cast to int for the SDL_Rect/SDL_Point return type.
    */
    SDL_Rect worldToScreen(const SDL_Rect &worldRect) const;
    SDL_Point worldToScreen(const SDL_Point &worldPoint) const;

private:
    // Private members to store the dimensions of the entire map
    int mapWidth;
    int mapHeight;
};