#include "Level.h"
#include "Camera.h"
#include "TextureManager.h"
#include "Utils.h"
#include "AssetPathUtil.h"
#include <tmxlite/Layer.hpp>
#include <tmxlite/ObjectGroup.hpp>
#include <tmxlite/TileLayer.hpp>
#include <tmxlite/Tileset.hpp>
#include <SDL_image.h>
#include <iostream>
#include <algorithm>
#include <string>
#include <filesystem>
#include <limits>
#include <set>


Level::Level() :
        tileWidth(0), tileHeight(0), mapWidthPx(0), mapHeightPx(0),
        textureManager(nullptr), renderer(nullptr) {
}

Level::~Level() {
    // gidTextureMap does NOT own the textures; TextureManager does.
    // So, no SDL_DestroyTexture calls here for gidTextureMap.
}

bool Level::load(const std::filesystem::path& mapPath, SDL_Renderer* ren, TextureManager* texMan) {
    renderer = ren;
    textureManager = texMan;

    // mapPath here is already the absolute path provided by getAssetPath() from Game.cpp
    if (!std::filesystem::exists(mapPath)) {
        LOG_ERROR("Map file not found: " << mapPath.string());
        return false;
    }

    if (!map.load(mapPath.string())) { // tmx::Map::load takes std::string
        LOG_ERROR("Failed to load TMX map: " << mapPath.string());
        return false;
    }

    tileWidth = map.getTileSize().x;
    tileHeight = map.getTileSize().y;
    mapWidthPx = map.getTileCount().x * tileWidth;
    mapHeightPx = map.getTileCount().y * tileHeight;

    // Pass the original mapPath (which is absolute) to loadTilesets
    if (!loadTilesets(mapPath)) {
        LOG_ERROR("Failed to load tilesets for map: " << mapPath.string());
        return false;
    }

    parseObjectLayers(); // Populate collision vectors

    return true;
}


bool Level::loadTilesets(const std::filesystem::path& mapPath) {
    const auto &tilesets = map.getTilesets();

    // The directory where the .tmx file itself is located (e.g., .../Cave Flapper/assets/map_levels/map_assets/)
    // This is where TMXLite's relative paths will be resolved from.
    std::filesystem::path mapDir = mapPath.parent_path();

    // Track already processed image paths to avoid redundant loading
    std::set<std::string> processedImagePaths;

    for (const auto &ts : tilesets) {
        uint32_t firstGID = ts.getFirstGID();
        std::string rawImagePathStr = ts.getImagePath(); // This is the path *inside the TMX file*

        // Trim whitespace from the path string received from TMXLite
        rawImagePathStr.erase(0, rawImagePathStr.find_first_not_of(" \t\r\n"));
        rawImagePathStr.erase(rawImagePathStr.find_last_not_of(" \t\r\n") + 1);

        // CORE LOGIC for TMXLite IMAGE PATHS
        // Check if the path already contains "assets/" - if so, tmxlite has already resolved it
        std::filesystem::path tmxImageAbsPath;
        if (rawImagePathStr.find("assets/") == 0) {
            // tmxlite has already given us the full path
            tmxImageAbsPath = rawImagePathStr;
        } else {
            // Construct the full absolute path to the tileset image.
            // TMXLite's internal paths are relative to mapDir.
            tmxImageAbsPath = mapDir / rawImagePathStr;
            // Normalize the path (resolves ".." segments, etc.) for consistency.
            tmxImageAbsPath = tmxImageAbsPath.lexically_normal();
        }

        // Handle single sheet tilesets
        if (!rawImagePathStr.empty()) {
            // Check if this tileset image has already been processed
            std::string tilesetPathStr = tmxImageAbsPath.string();
            if (processedImagePaths.find(tilesetPathStr) != processedImagePaths.end()) {
                continue;
            }
            processedImagePaths.insert(tilesetPathStr);

            // Directly pass the absolute path to loadTexture.
            // textureManager->loadTexture expects a std::filesystem::path.
            SDL_Texture* sheetTex = textureManager->loadTexture(tmxImageAbsPath);
            if (!sheetTex) {
                LOG_ERROR("Failed to load tileset sheet texture: " << tmxImageAbsPath.string());
                return false;
            }
            // rest of your single sheet loading logic using sheetTex
            int sheetWidth = 0;
            int sheetHeight = 0;
            SDL_QueryTexture(sheetTex, nullptr, nullptr, &sheetWidth, &sheetHeight);

            int cols = ts.getColumnCount();
            uint32_t ts_tileWidth = ts.getTileSize().x;
            uint32_t ts_tileHeight = ts.getTileSize().y;

            if (cols == 0) {
                LOG_ERROR("Tileset " << ts.getName() << " has 0 columns specified. Cannot calculate tile source rectangles.");
                return false;
            }
            for (uint32_t id = 0; id < ts.getTileCount(); ++id) {
                int srcX_col = static_cast<int>(id % static_cast<uint32_t>(cols));
                int srcY_row = static_cast<int>(id / static_cast<uint32_t>(cols));

                SDL_Rect src = {
                        srcX_col * static_cast<int>(ts_tileWidth),
                        srcY_row * static_cast<int>(ts_tileHeight),
                        static_cast<int>(ts_tileWidth),
                        static_cast<int>(ts_tileHeight)
                };
                gidTextureMap[firstGID + id] = {sheetTex, src};
            }
        }
            // --- Handle individual image collection tilesets ---
        else {
            for (const auto &tile : ts.getTiles()) {
                if (tile.imagePath.empty()) {
                    continue;
                }
                std::string tileImgRawPathStr = tile.imagePath;

                tileImgRawPathStr.erase(0, tileImgRawPathStr.find_first_not_of(" \t\r\n"));
                tileImgRawPathStr.erase(tileImgRawPathStr.find_last_not_of(" \t\r\n") + 1);

                // Check if the path already contains "assets/" - if so, tmxlite has already resolved it
                std::filesystem::path tmxTileImageAbsPath;
                if (tileImgRawPathStr.find("assets/") == 0) {
                    // tmxlite has already given us the full path
                    tmxTileImageAbsPath = tileImgRawPathStr;
                } else {
                    // Construct the full absolute path for individual tiles
                    // The tile images are relative to the .tsx file location, not the .tmx file location
                    // Since the .tsx files are in CaveImages/ subdirectory, we need to include that
                    tmxTileImageAbsPath = mapDir / "CaveImages" / tileImgRawPathStr;
                    tmxTileImageAbsPath = tmxTileImageAbsPath.lexically_normal();
                }

                // Check if this individual tile image has already been processed
                std::string tilePathStr = tmxTileImageAbsPath.string();
                if (processedImagePaths.find(tilePathStr) != processedImagePaths.end()) {
                    // Still need to add the texture to gidTextureMap, but reuse the existing texture
                    SDL_Texture* existingTex = textureManager->loadTexture(tmxTileImageAbsPath);
                    if (existingTex) {
                        int width = 0;
                        int height = 0;
                        SDL_QueryTexture(existingTex, nullptr, nullptr, &width, &height);
                        gidTextureMap[firstGID + tile.ID] = {existingTex, {0, 0, width, height}};
                    }
                    continue;
                }
                processedImagePaths.insert(tilePathStr);

                // LOG_INFO("DEBUG: Attempting to load individual tile image: " << tmxTileImageAbsPath.string()); // For extra debug

                // Directly pass the absolute path to loadTexture
                SDL_Texture* tex = textureManager->loadTexture(tmxTileImageAbsPath);
                if (tex) {
                    int width = 0;
                    int height = 0;
                    SDL_QueryTexture(tex, nullptr, nullptr, &width, &height);
                    gidTextureMap[firstGID + tile.ID] = {tex, {0, 0, width, height}};
                } else {
                    LOG_ERROR("Failed to load individual tile texture: " << tmxTileImageAbsPath.string());
                }
            }
        }
    }
    return true;
}

// Reads all object layers from Tiled map
void Level::parseObjectLayers() {
    noDamageWalls.clear();
    deathWalls.clear();
    endOfLevelObjects.clear();

    for (const auto &layer: map.getLayers()) {
        if (layer->getType() == tmx::Layer::Type::Object) {
            const auto *objGroup = dynamic_cast<const tmx::ObjectGroup *>(layer.get());
            if (!objGroup) continue;

            for (const auto &obj: objGroup->getObjects()) {
                bool isNoDamage = false;
                bool isEndOfLevel = false;
                bool isDeathObject = false; // <-- General flag for any death object

                for (const auto &prop: obj.getProperties()) {
                    if (prop.getName() == "no_damage") {
                        isNoDamage = true;
                    } else if (prop.getName() == "end_of_level") {
                        isEndOfLevel = true;
                    } else if (prop.getName() == "death") {
                        isDeathObject = true; // This property means it's a death object regardless of shape
                    }
                }

                // Handle Rectangles and Ellipses (which are treated as AABBs for collision)
                if (obj.getShape() == tmx::Object::Shape::Rectangle || obj.getShape() == tmx::Object::Shape::Ellipse) {
                    if (isNoDamage) {
                        noDamageWalls.push_back({
                                                        (int) obj.getPosition().x,
                                                        (int) obj.getPosition().y,
                                                        (int) obj.getAABB().width,
                                                        (int) obj.getAABB().height
                                                });
                    }
                    if (isEndOfLevel) {
                        endOfLevelObjects.push_back({
                                                            (int) obj.getPosition().x,
                                                            (int) obj.getPosition().y,
                                                            (int) obj.getAABB().width,
                                                            (int) obj.getAABB().height
                                                    });
                    }
                    if (isDeathObject) { // Add to deathWalls if it's a death object (rectangle/ellipse)

                        CollisionPolygon deathRectPoly;
                        deathRectPoly.aabb.x = (int) obj.getPosition().x;
                        deathRectPoly.aabb.y = (int) obj.getPosition().y;
                        deathRectPoly.aabb.w = (int) obj.getAABB().width;
                        deathRectPoly.aabb.h = (int) obj.getAABB().height;
                        // worldPoints remains empty, which your collision check handles:

                        deathWalls.push_back(deathRectPoly);
                        // LOG_ERROR("DEBUG: Added Death Rectangle/Ellipse: " << deathRectPoly.aabb.x << "," << deathRectPoly.aabb.y << "," << deathRectPoly.aabb.w << "," << deathRectPoly.aabb.h);
                        // If deathRectPoly represents a simple rectangle, the CollisionPolygon object will contain only an AABB (aabb).
                        // If deathRectPoly represents a polygon, the CollisionPolygon will contain both the AABB and the worldPoints list.
                    }
                }
                    // Handle Polygons specifically (they must be death objects)
                else if (isDeathObject && obj.getShape() == tmx::Object::Shape::Polygon) {
                    CollisionPolygon poly;
                    const auto &polygonPointsVector = obj.getPoints();

                    if (polygonPointsVector.empty()) {
                        // LOG_ERROR("Warning: Death Wall Polygon has no points. Skipping.");
                        continue;
                    }

                    int minX = std::numeric_limits<int>::max();
                    int minY = std::numeric_limits<int>::max();
                    int maxX = std::numeric_limits<int>::min();
                    int maxY = std::numeric_limits<int>::min();

                    for (const auto &point: polygonPointsVector) {
                        int worldX = (int) (obj.getPosition().x + point.x);
                        int worldY = (int) (obj.getPosition().y + point.y);
                        poly.worldPoints.push_back({worldX, worldY});

                        if (worldX < minX) minX = worldX;
                        if (worldY < minY) minY = worldY;
                        if (worldX > maxX) maxX = worldX;
                        if (worldY > maxY) maxY = worldY;
                    }

                    poly.aabb.x = minX;
                    poly.aabb.y = minY;
                    poly.aabb.w = maxX - minX;
                    poly.aabb.h = maxY - minY;

                    deathWalls.push_back(poly);
                     // LOG_ERROR("DEBUG: Added Death Polygon: " << poly.aabb.x << "," << poly.aabb.y << "," << poly.aabb.w << "," << poly.aabb.h);
                }
            }
        }
    }
}

    void Level::render(SDL_Renderer *renderer, const Camera *camera, float backgroundParallaxFactorX,float backgroundParallaxFactorY) {
        SDL_Rect cameraViewRect = camera->getViewRect(); // Get the integer rect for rendering
        for (auto &layer: map.getLayers()) {
            if (layer->getType() != tmx::Layer::Type::Object) continue;
            auto objGroup = dynamic_cast<const tmx::ObjectGroup *>(layer.get());
            if (!objGroup) continue;

            // Check if this is one of the object groups we want to render visuals for
            if (objGroup->getName() == "Background" ||
                objGroup->getName() == "CaveWalls" ||
                objGroup->getName() == "DeathWalls" ||
                objGroup->getName() == "EndOfLevel") {

                for (auto &obj: objGroup->getObjects()) {
                    uint32_t gid = obj.getTileID();
                    if (!gid) continue;

                    if (gidTextureMap.count(gid) == 0) {
                        std::cerr << "Warning: No TileInfo found for GID " << gid << " in parallax object layer "
                                  << objGroup->getName() << ".\n";
                        continue;
                    }
                    TileInfo &ti = gidTextureMap[gid];

                    if (ti.tex) {
                        float currentParallaxFactorX = 1.0f;
                        float currentParallaxFactorY = 1.0f;
                        int verticalDisplayOffset = 0; // Initialize to 0 for each object

                        // Apply specific offsets based on the object group name
                        if (objGroup->getName() == "Background") {
                            currentParallaxFactorX = backgroundParallaxFactorX;
                            currentParallaxFactorY = backgroundParallaxFactorY;
                            verticalDisplayOffset = -800; // Original value for Background
                        } else if (objGroup->getName() == "CaveWalls") {
                            currentParallaxFactorX = 1.0f;
                            currentParallaxFactorY = 1.0f;
                            verticalDisplayOffset = -32; // Original value for CaveWalls. Adjust as needed.
                        } else if (objGroup->getName() == "EndOfLevel") {
                            currentParallaxFactorX = 1.0f;
                            currentParallaxFactorY = 1.0f;
                            verticalDisplayOffset = 0; // Original value for EndOfLevel. Adjust as needed.
                        } else if (objGroup->getName() == "DeathWalls") {
                            currentParallaxFactorX = 1.0f;
                            currentParallaxFactorY = 1.0f;
                            verticalDisplayOffset = 0; // <--- **Adjust this value for DeathWalls**
                            // Start with 0, then try -8, -16, +8, +16 etc.
                            // until the visual aligns perfectly with the red outline.
                        }

                        int drawX = static_cast<int>(obj.getAABB().left - (camera->x * currentParallaxFactorX));
                        int drawY = static_cast<int>(obj.getAABB().top - (camera->y * currentParallaxFactorY));

                        SDL_Rect destRect = {drawX, drawY + verticalDisplayOffset, (int) obj.getAABB().width,
                                             (int) obj.getAABB().height};
                        SDL_RenderCopy(renderer, ti.tex, &ti.src, &destRect);
                    }
                }
            }
        }

        for (const auto &layer: map.getLayers()) {
            if (layer->getType() != tmx::Layer::Type::Tile) continue;

            const auto tileLayer = dynamic_cast<const tmx::TileLayer *>(layer.get());
            if (!tileLayer) continue;

            const auto &tiles = tileLayer->getTiles();
            for (size_t i = 0; i < tiles.size(); ++i) {
                uint32_t gid = tiles[i].ID;
                if (!gid) continue;

                if (gidTextureMap.count(gid) == 0) {
                    std::cerr << "Warning: GID " << gid << " not found in texture map for tile layer.\n";
                    continue;
                }

                const TileInfo &ti = gidTextureMap.at(gid);

                int x = (i % map.getTileCount().x) * tileWidth;
                int y = (i / map.getTileCount().x) * tileHeight;

                SDL_Rect destRect = camera->worldToScreen({x, y, tileWidth, tileHeight});

                SDL_RenderCopy(renderer, ti.tex, &ti.src, &destRect);
            }
        }
    }