cmake_minimum_required(VERSION 3.25)
# Embed compile-time debug information in objects; avoid a shared PDB server.
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT Embedded)
project(RasterLab LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# This VS installation contains only the zh-CN compiler messages. CMake can
# misdecode its UTF-8 /showIncludes prefix under the desktop host's code page.
# Repair only that known mojibake, preserving detection on other installations.
if(CMAKE_CL_SHOWINCLUDES_PREFIX MATCHES "娉ㄦ剰")
  set(CMAKE_CL_SHOWINCLUDES_PREFIX "注意: 包含文件: ")
endif()
if(NOT MSVC)
  message(FATAL_ERROR "The bundled reference libraries require Windows MSVC x64.")
endif()
set(CMAKE_CONFIGURATION_TYPES Debug CACHE STRING "Bundled Assimp is Debug only" FORCE)
if(CMAKE_BUILD_TYPE AND NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
  message(FATAL_ERROR "Use Debug with the bundled Assimp library.")
endif()
set(REF "${CMAKE_CURRENT_SOURCE_DIR}/../LearnOpenGL/Dependence")
add_executable(RasterLab src/main.cpp src/FileDialog.cpp src/Graphics.cpp src/Scene.cpp src/Renderer.cpp)
target_sources(RasterLab PRIVATE
  src/FileDialog.h src/Graphics.h src/Scene.h src/Renderer.h
  shaders/surface.vert shaders/surface.frag shaders/shadow.vert shaders/shadow.frag)
set_source_files_properties(shaders/surface.vert shaders/surface.frag
  shaders/shadow.vert shaders/shadow.frag PROPERTIES HEADER_FILE_ONLY TRUE)
source_group("Shaders" FILES shaders/surface.vert shaders/surface.frag
  shaders/shadow.vert shaders/shadow.frag)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT RasterLab)
target_include_directories(RasterLab PRIVATE src "${REF}/GLFW/include" "${REF}/GLEW/include"
  "${REF}/glm" "${REF}/assimp/include" "${REF}/stbimage")
target_compile_definitions(RasterLab PRIVATE GLEW_STATIC GLFW_INCLUDE_NONE NOMINMAX
  RASTER_ROOT="${CMAKE_CURRENT_SOURCE_DIR}" REFERENCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/..")
target_compile_options(RasterLab PRIVATE /utf-8 /W4 /permissive- /wd4100 /wd4244 /wd4267)
target_link_libraries(RasterLab PRIVATE "${REF}/GLFW/glfw3.lib" "${REF}/GLEW/glew32s.lib"
  "${REF}/assimp/assimp-vc143-mtd.lib" opengl32 user32 gdi32 shell32 comdlg32)
add_custom_command(TARGET RasterLab POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${REF}/assimp/assimp-vc143-mtd.dll" "$<TARGET_FILE_DIR:RasterLab>")
set_property(TARGET RasterLab PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
