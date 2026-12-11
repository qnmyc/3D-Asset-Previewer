#pragma once
#include <string>
struct GLFWwindow;

// Returns a UTF-8 path, or an empty string when the user cancels.
std::string chooseModelFile(GLFWwindow *window);
