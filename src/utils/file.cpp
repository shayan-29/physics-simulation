#include "utils/file.hpp"

#include <fstream>
#include <sstream>

#include "utils/exception.hpp"

std::filesystem::path vps::toAbsolutePath(const std::filesystem::path& relativePath) {
  if (relativePath.is_absolute())
    return relativePath;

  // Converting the given path to an absolute path
  std::filesystem::path absolutePath = ROOT_DIR;
  const std::string rootDirStr = ROOT_DIR.string();
  if (rootDirStr[rootDirStr.length() - 1] != '/')
    absolutePath += '/';
  absolutePath += relativePath;
  return absolutePath;
}

std::vector<char> vps::readFile(std::filesystem::path path) {
  // Converting the given path to an absolute path if we need to
  if (path.is_relative())
    path = vps::toAbsolutePath(path);
  std::string absolutePathStr = path.string();

  // Opening the file with two flags:
  // * ate: Start reading at the end of the file
  // * binary: Read the file as binary file (avoid text transformations)
  std::ifstream file(absolutePathStr, std::ios::ate | std::ios::binary);
  if (!file.is_open())
    throw_exception("failed to open file: " +
                    (absolutePathStr.size() != 0 ? absolutePathStr : "{empty file}"));

  // The advantage of starting to read at the end of the file is that we can use the read position
  // to determine the size of the file and allocate a buffer:
  size_t fileSize = (size_t)file.tellg();
  std::vector<char> buffer(fileSize);

  // After that, we can seek back to the beginning of the file and read all of the bytes at once:
  file.seekg(0);
  file.read(buffer.data(), fileSize);
  file.close();

  return buffer;
}

/**
 * @brief Helper function to recursively traverse a directory and find all the files that match
 * the given regex
 *
 * @param dir The directory to traverse
 * @param regex The regex to match
 * @param paths The current set of paths that match the regex
 * @return std::vector<std::filesystem::path> The paths in `dir` that match `regex`
 */
std::vector<std::filesystem::path> _findPaths(std::filesystem::path dir,
                                              std::regex regex,
                                              std::vector<std::filesystem::path> paths) {
  for (const auto& entry : std::filesystem::directory_iterator(dir)) {
    std::filesystem::path entryPath = entry.path();
    if (entry.is_regular_file()) {
      if (std::regex_match(entryPath.string(), regex))
        paths.emplace_back(entryPath);
    } else
      paths = _findPaths(entry, regex, paths);
  }
  return paths;
}

/**
 * @brief Function to recursively traverse a directory and find all the files that match the given
 * regex
 *
 * @param dir The directory to traverse
 * @param regex The regex to match
 * @return std::vector<std::filesystem::path> The paths in `dir` that match `regex`
 */
std::vector<std::filesystem::path> vps::findPaths(std::filesystem::path dir, std::regex regex) {
  if (dir.is_relative())
    dir = vps::toAbsolutePath(dir);

  if (!std::filesystem::exists(dir)) {
    std::ostringstream o;
    o << "Path at " << dir.string() << " does not exist";
    throw_exception(o.str());
  }

  return _findPaths(dir, regex, std::vector<std::filesystem::path>());
}
