#pragma once
#include <SDL.h>
#include <vector>

// Structure to store a collision polygon
struct CollisionPolygon {
    SDL_Rect aabb; // The AABB of the polygon for a quick pre-check
    std::vector<SDL_Point> worldPoints; // Points of the polygon in world coordinates
};

// Helper function for point-in-polygon (Ray Casting Algorithm)
bool isPointInPolygon(const SDL_Point& point, const std::vector<SDL_Point>& polygon);

// Function to check for collision between an AABB (rectangle) and a convex polygon
bool checkRectPolygonCollision(const SDL_Rect& rect, const std::vector<SDL_Point>& polygonPoints);