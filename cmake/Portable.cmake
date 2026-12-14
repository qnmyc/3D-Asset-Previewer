include(FetchContent)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "")
set(USE_MSVC_RUNTIME_LIBRARY_DLL OFF CACHE BOOL "")
set(USE_STATIC_CRT ON CACHE BOOL "")
foreach(opt GLFW_BUILD_EXAMPLES GLFW_BUILD_TESTS GLFW_BUILD_DOCS GLFW_INSTALL
            ASSIMP_BUILD_TESTS ASSIMP_INSTALL ASSIMP_WARNINGS_AS_ERRORS
            ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT)
  set(${opt} OFF CACHE BOOL "")
endforeach()
foreach(opt ASSIMP_NO_EXPORT ASSIMP_BUILD_ZLIB ASSIMP_BUILD_GLTF_IMPORTER
            ASSIMP_BUILD_OBJ_IMPORTER ASSIMP_BUILD_FBX_IMPORTER)
  set(${opt} ON CACHE BOOL "")
endforeach()

set(glfw_url "https://codeload.github.com/glfw/glfw/tar.gz/refs/tags/3.4")
if(EXISTS "${CMAKE_SOURCE_DIR}/build/glfw-3.4.tar.gz")
  set(glfw_url "${CMAKE_SOURCE_DIR}/build/glfw-3.4.tar.gz")
endif()
FetchContent_Declare(glfw URL "${glfw_url}"
  URL_HASH SHA256=c038d34200234d071fae9345bc455e4a8f2f544ab60150765d7704e08f3dac01)
set(assimp_url "https://codeload.github.com/assimp/assimp/tar.gz/refs/tags/v5.4.3")
if(EXISTS "${CMAKE_SOURCE_DIR}/build/assimp-5.4.3.tar.gz")
  set(assimp_url "${CMAKE_SOURCE_DIR}/build/assimp-5.4.3.tar.gz")
endif()
FetchContent_Declare(assimp URL "${assimp_url}"
  URL_HASH SHA256=66dfbaee288f2bc43172440a55d0235dfc7bf885dda6435c038e8000e79582cb)
FetchContent_MakeAvailable(glfw assimp)
target_link_libraries(RasterLab PRIVATE glfw assimp)
target_compile_definitions(RasterLab PRIVATE RASTER_PORTABLE)
target_include_directories(RasterLab PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

# Keep the editable GLSL files in the development tree only.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${SHADERS})
set(header "static const char *embeddedShader(const std::string &name) {\n")
foreach(shader IN LISTS SHADERS)
  get_filename_component(name "${shader}" NAME)
  file(READ "${shader}" code)
  string(APPEND header "    if (name == \"${name}\") return R\"GLSL(${code})GLSL\";\n")
endforeach()
string(APPEND header "    throw std::runtime_error(\"Unknown shader: \" + name);\n}\n")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/EmbeddedShaders.h" CONTENT "${header}")
file(READ "${assimp_SOURCE_DIR}/LICENSE" assimp_license)
file(READ "${glfw_SOURCE_DIR}/LICENSE.md" glfw_license)
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/Notices.h"
  CONTENT "constexpr char notices[] = R\"NOTICE(${assimp_license}\n${glfw_license})NOTICE\";\n")
