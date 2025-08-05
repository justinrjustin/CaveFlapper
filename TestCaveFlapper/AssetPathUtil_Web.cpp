#include "AssetPathUtil.h"
#include <string>

std::string getAssetBasePath() {
    // For Emscripten web builds, assets are embedded at the root of the virtual filesystem
    // The base path is "/assets/" in the virtual filesystem
    return "/assets/";
}

std::filesystem::path getAssetPath(const std::string& relativePath) {
    // For Emscripten web builds, assets are embedded at the root of the virtual filesystem
    // So we need to prepend "/assets/" to the relative path (absolute path from root)
    return std::filesystem::path("/assets/" + relativePath);
} 