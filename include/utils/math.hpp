#pragma once
#ifndef UTILS_MATH_HPP
#define UTILS_MATH_HPP

#include "utils/exception.hpp"

namespace vps {
// the -> symbol in a function declaration indicates a trailing return type. This syntax allows you
// to specify the return type of a function after the parameter list for when the return type
// depends on certain properties of the parameters
// decltype is a keyword in C++ that allows you to query the type of an expression at compile time.
// It effectively lets you determine the type without having to explicitly specify it.
// Also, since `roundToNextNearestMultiple` is a template function, it's recommended to have its
// implementation in its header file
/**
 * @brief Rounds `num` to the nearest multiple of `multiple`
 *
 * @tparam T1 The data type of `num`
 * @tparam T2 The data type of `multiple`
 * @param num
 * @param multiple
 * @return decltype(num + multiple) The type that is determined in compile time based on T1 and T2
 */
template <typename T1, typename T2>
auto roundToNextNearestMultiple(T1 num, T2 multiple) -> decltype(num + multiple) {
  if (multiple == 0)
    throw_exception("Multiple cannot be zero.");
  return ((num / multiple) + 1) * multiple;
}
}  // namespace vps

#endif
