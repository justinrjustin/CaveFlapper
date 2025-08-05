#include "Camera.h"
#include "Utils.h"
#include <algorithm>

Camera::Camera(int logicalWidth, int logicalHeight, int mapW, int mapH)
        : x(0.0f), y(0.0f), w(logicalWidth), h(logicalHeight), // Initialize float members
          mapWidth(mapW), mapHeight(mapH) {}

void Camera::clamp() {
    // Clamp the camera to stay within map bounds
    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }
    // Use float for the calculations here
    if (x + w > mapWidth) {
        x = (float)mapWidth - w; // Cast mapWidth to float for correct calculation
    }
    if (y + h > mapHeight) {
        y = (float)mapHeight - h; // Cast mapHeight to float for correct calculation
    }


    //std::cout << "CLAMP DEBUG: Entering clamp. x: " << x << ", y: " << y << ", w: " << w << ", h: " << h << ", mapWidth: " << mapWidth << std::endl;

}

// Define the worldToScreen functions here
SDL_Rect Camera::worldToScreen(const SDL_Rect& worldRect) const {
    return {
            worldRect.x - static_cast<int>(x), // Use Camera's float 'x'
            worldRect.y - static_cast<int>(y), // Use Camera's float 'y'
            worldRect.w,
            worldRect.h
    };
}

SDL_Point Camera::worldToScreen(const SDL_Point& worldPoint) const {
    return {
            worldPoint.x - static_cast<int>(x), // Use Camera's float 'x'
            worldPoint.y - static_cast<int>(y)  // Use Camera's float 'y'
    };
}