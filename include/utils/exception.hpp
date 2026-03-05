#pragma once
#ifndef UTILS_EXCEPTION_HPP
#define UTILS_EXCEPTION_HPP

#include <execinfo.h>
#include <algorithm>
#include <array>
#include <iostream>
#include <memory>
#include <sstream>
#include <vector>

namespace vps {
// There is no given way to print exceptions with line numbers and more details, so we have to
// create our own exception class and a macro to handle all that. See
// https://stackoverflow.com/questions/348833/how-to-know-the-exact-line-of-code-where-an-exception-has-been-caused
class my_exception : public std::exception {
  std::string msg;

 public:
  my_exception(const std::string& arg, const char* file, int line) {
    std::ostringstream o;
    o << file << ":" << line << ": " << arg;
    msg = o.str();
  }
  ~my_exception() throw() {}

  void printCallStack() const {
    void* array[10];
    size_t size;

    size = backtrace(array, 10);
    char** symbols = backtrace_symbols(array, size);

    if (symbols == nullptr) {
      std::cerr << "Error retrieving backtrace symbols\n";
      return;
    }
    std::cerr << "Traceback (most recent call last):" << std::endl;

    std::vector<std::string> symbolsStr(size);
    for (size_t i = 0; i < size; i++)
      symbolsStr[i] = std::string(symbols[i]);

    for (size_t i = 0; i < size; ++i) {
      ExecAndAddr ea = getExecutableAndAddr(symbolsStr[i]);
      std::string command = "addr2line -e " + ea.exec + " " + ea.addr;

      std::array<char, 128> buffer;
      std::string result;

      // Execute the command and capture the output
      std::unique_ptr<FILE, int (*)(FILE*)> pipe(popen(command.c_str(), "r"), pclose);
      if (pipe)
        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr)
          result += buffer.data();
      else
        result = "\n";

      std::cerr << "\t" << symbols[i] << " -> " << result;
    }

    free(symbols);
  }

  const char* what() const throw() {
    printCallStack();
    return msg.c_str();
  }

 private:
  struct ExecAndAddr {
    std::string exec;
    std::string addr;
  };

  ExecAndAddr getExecutableAndAddr(const std::string call) const {
    std::stringstream ss(call);
    std::string executable, addr;
    ss >> executable;

    executable.pop_back();  // Discard ')'
    char c = executable[executable.size() - 1];
    while (c != '(') {
      addr += c;

      executable.pop_back();
      c = executable[executable.size() - 1];
    }
    executable.pop_back();  // Discard '('
    std::reverse(addr.begin(), addr.end());

    return ExecAndAddr{executable, addr};
  }
};
}  // namespace vps
#define throw_exception(arg) throw vps::my_exception(arg, __FILE__, __LINE__);

#endif