#include "AssetPathUtil.h"

#import <Foundation/Foundation.h> // Required for NSBundle
#include <iostream>
#include <filesystem>
#include <SDL.h>         // For SDL_GetBasePath() as a fallback

// Static variable to store the determined base asset path once
static std::filesystem::path s_cachedAssetBasePath;
static bool s_assetBasePathInitialized = false;

std::string getAssetBasePath() {
    if (!s_assetBasePathInitialized) {
        @autoreleasepool {
            // 1. Try to find the Resources directory within a macOS .app bundle
            NSBundle *mainBundle = [NSBundle mainBundle];
            if (mainBundle) {
                NSString *resourcesPath = [mainBundle resourcePath];
                if (resourcesPath) {
                    std::string pathStr = std::string([resourcesPath UTF8String]);
                    // Append "assets" to the path if it exists within the bundle's Resources
                    // This is for the structure CaveFlapper.app/Contents/Resources/assets/
                    s_cachedAssetBasePath = std::filesystem::path(pathStr) / "assets";
                    s_assetBasePathInitialized = true;
                    std::cerr << "DEBUG: AssetPathUtil: Found macOS bundle assets path: " << s_cachedAssetBasePath.string() << std::endl;
                }
            }
        }

        // 2. Fallback for development (e.g., running raw executable from cmake-build-debug)
        if (!s_assetBasePathInitialized) {
            char* basePathCStr = SDL_GetBasePath(); // Gets the directory containing the executable
            if (basePathCStr) {
                std::filesystem::path executableDir = basePathCStr;
                SDL_free(basePathCStr);

                // Option A: Assets are in project_root/assets
                // This assumes executable is in cmake-build-debug/CaveFlapper
                // Navigates from cmake-build-debug -> project_root -> assets
                s_cachedAssetBasePath = executableDir / ".." / ".." / "assets";
                s_cachedAssetBasePath = std::filesystem::canonical(s_cachedAssetBasePath); // Resolve ../..

                if (std::filesystem::exists(s_cachedAssetBasePath) && std::filesystem::is_directory(s_cachedAssetBasePath)) {
                    s_assetBasePathInitialized = true;
                    std::cerr << "DEBUG: AssetPathUtil: Fallback A: Derived project assets path: " << s_cachedAssetBasePath.string() << std::endl;
                } else {
                    // Option B: Assets are copied directly into cmake-build-debug/assets (e.g., via CMake POST_BUILD step)
                    // If your CMake is copying assets to cmake-build-debug/assets, then this is the path
                    s_cachedAssetBasePath = executableDir / "assets";
                    if (std::filesystem::exists(s_cachedAssetBasePath) && std::filesystem::is_directory(s_cachedAssetBasePath)) {
                        s_assetBasePathInitialized = true;
                        std::cerr << "DEBUG: AssetPathUtil: Fallback B: Found executable-relative assets path: " << s_cachedAssetBasePath.string() << std::endl;
                    }
                }
            }
        }


        if (!s_assetBasePathInitialized) {
            std::cerr << "ERROR: AssetPathUtil: Could not determine any valid base assets path.\n";
            return ""; // Return empty path if nothing was found
        }
    }

    return s_cachedAssetBasePath.string();
}

// getAssetPath should return std::filesystem::path as per AssetPathUtil.h
std::filesystem::path getAssetPath(const std::string& relativePath) {
    // Ensure the base path is initialized
    if (!s_assetBasePathInitialized) {
        getAssetBasePath(); // Call it to initialize if not already
    }
    // Construct and return a std::filesystem::path by combining the cached base path
    // with the relative path provided by the caller.
    return s_cachedAssetBasePath / relativePath;
}