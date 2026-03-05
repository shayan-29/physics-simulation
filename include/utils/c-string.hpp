#ifndef UTILS_C_STRING_HPP
#define UTILS_C_STRING_HPP

#include <cstring>

/**
 * @brief Appends a slash (/) to the end copy of the given c-string if it doesn't already end with
 * it. This function doesn't modify the argument.
 */
#define APPEND_SLASH_IF_MISSING(str) \
  ((strlen(str) == 0 || (str)[strlen(str) - 1] == '/') ? (str) : (std::string(str) + "/").c_str())

#define _DIRECTIVE_TO_CSTR(s) #s

/**
 * @brief Converts a directive value into a c-string

 * See https://gcc.gnu.org/onlinedocs/cpp/Stringizing.html as to how we can convert a preprocessor
 * directive into a string value
 */
#define DIRECTIVE_TO_CSTR(s) _DIRECTIVE_TO_CSTR(s)

#endif
