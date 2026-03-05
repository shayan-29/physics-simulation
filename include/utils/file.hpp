#pragma once
#ifndef UTILS_FILE_HPP
#define UTILS_FILE_HPP

#include <filesystem>
#include <regex>
#include <vector>

#include "utils/c-string.hpp"

// NOTE: DIRECTORY should be defined or else "main" would've thrown an error
#ifdef DIRECTORY
const std::filesystem::path ROOT_DIR = APPEND_SLASH_IF_MISSING(DIRECTIVE_TO_CSTR(DIRECTORY));
#else
const std::filesystem::path ROOT_DIR = "";
#endif

namespace vps {
/**
 * @brief Converts the given `relativePath` to an absolute path.
 *
 * @param relativePath
 * @return std::filesystem::path The absolute path with the given `relativePath`
 */
std::filesystem::path toAbsolutePath(const std::filesystem::path& relativePath);

/** @brief The full path to the assets directory */
const std::filesystem::path ASSETS_DIR = toAbsolutePath("assets/");
const std::filesystem::path MESH_PATH = toAbsolutePath("assets/models/mr-krabs.obj");
const std::filesystem::path TEXTURE_PATH = toAbsolutePath("assets/textures/sb_mrkrabs_texture.png");

/**
 * @brief Reads all of the bytes from the specified file and returns them in a byte array managed by
 * std::vector
 *
 * @param path the path of the file to read from. Can be relative or absolute. Be sure to specify
 * `isAbsolutePath` accordingly
 * @param isAbsolutePath (optional) indicates if `path` is absolute or relative. Defaults to `false`
 * (i.e., `path` is a relative path instead of absolute)
 * @return std::vector<char> the byte array containing the contents of `path`
 * @throws runtime_error if `path` cannot be opened
 */
std::vector<char> readFile(std::filesystem::path path);

/**
 * @brief Finds all files in the given directory that match the given regex
 *
 * @param parentDir The directory to search through
 * @param regex The regex the files should match
 * @return std::vector<std::filesystem::path>
 */
std::vector<std::filesystem::path> findPaths(std::filesystem::path parentDir, std::regex regex);
}  // namespace vps

#endif