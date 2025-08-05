#pragma once
#include <SDL.h>
#include <tmxlite/Map.hpp>
#include <tmxlite/ObjectGroup.hpp>
#include <tmxlite/TileLayer.hpp>
#include <string>
#include <vector>
#include <unordered_map>
#include <filesystem>
#include "Collision.h"
#include "TextureManager.h"

// Forward declaration for Camera
class Camera;

// Structure to hold texture and source rectangle for a tile
struct TileInfo {
    SDL_Texture* tex = nullptr;
    SDL_Rect src = {0, 0, 0, 0};
};

// New struct to hold renderable tile objects from object layers
// This is distinct from collision data, as a single Tiled object
// might have both visual (GID) and collision properties.
struct RenderableObject {
    SDL_Texture* texture;
    SDL_Rect srcRect;
    SDL_Rect destRectWorld; // x, y, width, height in world coordinates
    std::string objectGroupName; // To apply correct parallax/offset for rendering
};

class Level {
public:
    Level();
    ~Level();

    // Loads the TMX map, tilesets, and parses collision objects
    bool load(const std::filesystem::path& mapPath, SDL_Renderer* renderer, TextureManager* textureManager);

    // Renders all map layers (tile layers and renderable objects from object layers)
    void render(SDL_Renderer* renderer, const Camera* camera, float backgroundParallaxFactorX, float backgroundParallaxFactorY);

    // Getters for collision data (return const references to prevent external modification)
    const std::vector<SDL_Rect>& getNoDamageWalls() const { return noDamageWalls; }
    const std::vector<CollisionPolygon>& getDeathWalls() const { return deathWalls; }
    const std::vector<SDL_Rect>& getEndOfLevelObjects() const { return endOfLevelObjects; }

    int getMapWidthPixels() const { return mapWidthPx; }
    int getMapHeightPixels() const { return mapHeightPx; }

private:
    tmx::Map map;
    // Using unordered_map for potentially faster lookups if GIDs are sparse
    std::unordered_map<uint32_t, TileInfo> gidTextureMap;

    int tileWidth;
    int tileHeight;
    int mapWidthPx;
    int mapHeightPx;

    TextureManager* textureManager; // Pointer to the global texture manager
    SDL_Renderer* renderer; // Pointer to the main renderer

    // Collision object storage (in WORLD coordinates)
    std::vector<SDL_Rect> noDamageWalls;
    std::vector<CollisionPolygon> deathWalls; // Will now store *both* polygon and rectangular death objects
    std::vector<SDL_Rect> endOfLevelObjects;

    // Vector to store all pre-processed renderable tile objects from object layers
    std::vector<RenderableObject> renderableObjects;

    // Added mapPath parameter to loadTilesets
    bool loadTilesets(const std::filesystem::path& mapPath);
    void parseObjectLayers(); // This will be significantly changed in .cpp
};