cmake_minimum_required(VERSION 3.16)

# Sets project name
project(StarBirbs LANGUAGES CXX C)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Sets C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specifies required Qt components
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Gui)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt6 REQUIRED COMPONENTS OpenGL)
find_package(Qt6 REQUIRED COMPONENTS OpenGLWidgets)

# Allows you to include files from within those directories, without prefixing their filepaths
include_directories(src)

# Specifies .cpp and .h files to be passed to the compiler
add_executable(${PROJECT_NAME}
    src/main.cpp

    src/realtime.cpp
    src/mainwindow.cpp
    src/settings.cpp
    src/camera/camera.cpp
    src/render/mesh.cpp
    src/render/scenetarget.cpp
    src/render/shadowmap.cpp
    src/render/bloom.cpp
    src/scene/testscene.cpp
    src/tests/testcases.cpp

    src/mainwindow.h
    src/realtime.h
    src/settings.h
    src/utils/shaderloader.h
    src/camera/camera.h
    src/render/fullscreenquad.h
    src/render/mesh.h
    src/render/scenetarget.h
    src/render/shadowmap.h
    src/render/bloom.h
    src/scene/shapes.h
    src/scene/testscene.h
    src/tests/testcases.h
)

# GLM: this creates its library and allows you to `#include "glm/..."`
add_subdirectory(glm)

# GLEW: this creates its library and allows you to `#include "GL/glew.h"`
add_library(StaticGLEW STATIC glew/src/glew.c)
include_directories(${PROJECT_NAME} PRIVATE glew/include)

# Specifies libraries to be linked (Qt components, glew, etc)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt::Core
    Qt::Gui
    Qt::Widgets
    Qt::OpenGL
    Qt::OpenGLWidgets
    StaticGLEW
)

# Specifies other files (shaders are compiled into the executable, loaded via ":/resources/shaders/...")
qt6_add_resources(${PROJECT_NAME} "Resources"
    PREFIX
        "/"
    FILES
        resources/shaders/fullscreen.vert
        resources/shaders/shadow.vert
        resources/shaders/shadow.frag
        resources/shaders/toon.vert
        resources/shaders/toon.frag
        resources/shaders/bloom_down.frag
        resources/shaders/bloom_up.frag
        resources/shaders/composite.frag
        resources/shaders/sky.frag
)

# GLEW: this provides support for Windows (including 64-bit)
if (WIN32)
  add_compile_definitions(GLEW_STATIC)
  target_link_libraries(${PROJECT_NAME} PRIVATE
    opengl32
    glu32
  )
endif()

# Set this flag to silence warnings on Windows
if (MSVC OR MSYS OR MINGW)
  set(CMAKE_CXX_FLAGS "-Wno-volatile")
endif()
# Set this flag to silence warnings on MacOS
if (APPLE)
  set(CMAKE_CXX_FLAGS "-Wno-deprecated-volatile")
  target_link_libraries(${PROJECT_NAME} PRIVATE "-framework OpenGL")
endif()
