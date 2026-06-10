cmake_minimum_required(VERSION 3.16)
project(FrankenFS VERSION 0.1 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Dependencias ──────────────────────────────────────────────
find_package(OpenGL REQUIRED)
find_package(glfw3  REQUIRED)
find_package(glm    REQUIRED)
find_package(Freetype REQUIRED)

# GLAD (incluido en el repo como fuente)
add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

# stb_image (header-only, compilado una vez)
add_library(stb STATIC external/stb/stb_image_impl.cpp)
target_include_directories(stb PUBLIC external/stb)

# ── Fuentes del juego ─────────────────────────────────────────
file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(frankenfs ${SOURCES})

target_include_directories(frankenfs PRIVATE
    src
    external/glad/include
    external/stb
    ${FREETYPE_INCLUDE_DIRS}
)

target_link_libraries(frankenfs PRIVATE
    OpenGL::GL
    glfw
    glm::glm
    Freetype::Freetype
    glad
    stb
)

# Copiar assets al directorio de build
add_custom_command(TARGET frankenfs POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:frankenfs>/assets
)
add_custom_command(TARGET frankenfs POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/src/shaders $<TARGET_FILE_DIR:frankenfs>/shaders
)

# Flags de compilación
if(MSVC)
    target_compile_options(frankenfs PRIVATE /W4)
else()
    target_compile_options(frankenfs PRIVATE -Wall -Wextra -O2)
endif()
