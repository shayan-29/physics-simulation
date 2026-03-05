#define GLFW_INCLUDE_VULKAN

#include <gtest/gtest.h>
#include <cstring>
#include <iostream>

#include <GLFW/glfw3.h>  // NOTE: Always include GLFW AFTER you include vulkan_core, or else you'll get a compiler error

#include "application.hpp"
#include "debug-messenger.hpp"
#include "instance.hpp"
#include "utils/exception.hpp"

// If you want to throw an error due to a preproccessor macro's definition, create a condtional
// branch here and set `errorMsg` to a string representing the error you would like to throw
#ifndef DIRECTORY
const std::string errorMsg =
    "The 'DIRECTORY' preprocessor macro is not defined. Compile this program with the "
    "flag\"-DDIRECTORY=$(PROJ_ROOT_DIR)\", where PROJ_ROOT_DIR is the root directory of this "
    "project";
#else
const std::string errorMsg = "";
#endif

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored \
    "-Wtautological-compare"  // comparison of unsigned expression < 0 is always false
#pragma clang diagnostic ignored "-Wunused-private-field"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wmissing-field-initializers"
#pragma clang diagnostic ignored "-Wnullability-completeness"
#endif

int main(int argc, char** argv) {
  bool isTest = false;  // Flag for if we need to run tests
  for (int i = 0; i < argc; i++) {
    const char* arg = argv[i];

    // Checking if we need to run tests
    if (strcmp(arg, "test") == 0)
      isTest = true;
  }

  // This should always be the first thing to initialize
  glfwInit();

  // Because GLFW was originally designed to create an OpenGL context, we need
  // to tell it to not create an OpenGL context
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

  // Initializing the vulkan instance and the application for it
  vps::createInstance();
  vpsDebugMessenger::create();
  Application app;

  try {
    if (errorMsg.size() > 0)
      throw_exception(errorMsg);

    if (isTest) {
      // Running all unit tests
      testing::InitGoogleTest(&argc, argv);
      return RUN_ALL_TESTS();
    }

    // Running the app
    app.run();
  } catch (const std::exception& e) {
    e.what();
    return EXIT_FAILURE;
  }

  // Destroying the app and vulkan instance
  app.destroy();
  vpsDebugMessenger::destroy();
  vps::destroyInstance();
  glfwTerminate();

  return EXIT_SUCCESS;
}
