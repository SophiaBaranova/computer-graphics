cmake_minimum_required(VERSION 3.16)
project(VirtualRoom LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Static MSVC runtime (here and in GLFW/Assimp below): the .exe runs on a PC without the VC++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(USE_MSVC_RUNTIME_LIBRARY_DLL OFF CACHE BOOL "" FORCE)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(external/glfw)

# Assimp: static, import-only and only the glTF importer, so its first build is shorter. Own zlib:
# Windows has no system one. Its own warnings are not ours to fix
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(USE_STATIC_CRT ON CACHE BOOL "" FORCE)
add_subdirectory(external/assimp)

add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

add_executable(VirtualRoom
    src/main.cpp
    src/Application.cpp
    src/Window.cpp
    src/Shader.cpp
    src/Mesh.cpp
    src/MeshFactory.cpp
    src/Camera.cpp
    src/Texture.cpp
    src/Light.cpp
    src/SceneObject.cpp
    src/Scene.cpp
    src/Renderer.cpp
    src/objects/Room.cpp
    src/objects/Carpet.cpp
    src/objects/Sofa.cpp
    src/objects/Pillow.cpp
    src/objects/Armchair.cpp
    src/objects/Backrest.cpp
    src/objects/Arc.cpp
    src/objects/CoffeeTable.cpp
    src/objects/SideTable.cpp
    src/objects/Bookshelf.cpp
    src/objects/Book.cpp
    src/objects/CeilingLamp.cpp
    src/objects/WindowFrame.cpp
    src/Model.cpp
    src/objects/ImportedObject.cpp
)
# Lets files in src/objects include "SceneObject.h", and Scene.cpp include "objects/Room.h"
target_include_directories(VirtualRoom PRIVATE src)
target_include_directories(VirtualRoom SYSTEM PRIVATE external/glm external/stb)
# Assimp's headers (and its generated config.h) as system headers: no warnings from them under our flags
target_include_directories(VirtualRoom SYSTEM PRIVATE external/assimp/include
                           ${CMAKE_CURRENT_BINARY_DIR}/external/assimp/include)
target_link_libraries(VirtualRoom PRIVATE glfw glad assimp)
# Relative path: the app is started from the repository root, next to assets/
target_compile_definitions(VirtualRoom PRIVATE ASSETS_DIR="assets/")
# The executable goes to the repository root, next to assets/. The generator expression stops
# multi-config generators (Visual Studio) from adding a Release/ or Debug/ subfolder
set_target_properties(VirtualRoom PROPERTIES RUNTIME_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}>")

if(MSVC)
    # /utf-8: the window title contains Cyrillic characters
    target_compile_options(VirtualRoom PRIVATE /utf-8 /W4)
else()
    target_compile_options(VirtualRoom PRIVATE -Wall -Wextra -Wpedantic)
endif()
