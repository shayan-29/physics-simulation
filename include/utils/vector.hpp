#ifndef UTILS_VECTOR_HPP
#define UTILS_VECTOR_HPP

#include <vector>

namespace vps {
/**
 * @brief Flattens the given 2D vector into a 1D Vector
 *
 * @tparam T
 * @param vector2D
 * @return std::vector<T>
 */
template <typename T>
std::vector<T> flatten(const std::vector<std::vector<T>>& vector2D) {
  std::vector<T> vec;
  for (const auto& row : vector2D)
    vec.insert(vec.end(), row.begin(), row.end());
  return vec;
}
}  // namespace vps

#endif