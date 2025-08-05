#pragma once

#include <string>
#include <filesystem>
std::string getAssetBasePath();

// A helper function to combine base path and relative asset path
// This function returns a std::filesystem::path 
std::filesystem::path getAssetPath(const std::string& relativePath);