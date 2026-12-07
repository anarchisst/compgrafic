cmake_minimum_required(VERSION 3.20)
project(cg LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT cg)

# --- GLFW және GLM: CMake оларды GitHub-тан өзі жүктейді ---
include(FetchContent)

set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND  OFF CACHE BOOL "" FORCE)  # қосымша пакеттер керек болмасын

FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4 GIT_SHALLOW TRUE)
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glfw glm)

find_package(OpenGL REQUIRED)

# --- Бүкіл бағдарлама: бір ғана файл ---
add_executable(cg
    main.cpp
    external/glad/src/gl.c
)

target_include_directories(cg PRIVATE
    external/glad/include
    external/stb
)

target_link_libraries(cg PRIVATE OpenGL::GL glfw glm::glm)

# Ассеттерді кодта табу үшін (11-аптадан бастап керек)
target_compile_definitions(cg PRIVATE
    ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

# --- Пирамида: бөлек бағдарлама (main.cpp-ға тимейді) ---
add_executable(pyramid
    pyramid.cpp
    external/glad/src/gl.c
)

target_include_directories(pyramid PRIVATE
    external/glad/include
)

target_link_libraries(pyramid PRIVATE OpenGL::GL glfw glm::glm)


add_executable(week4
    week4/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week4 PRIVATE
    external/glad/include
)

target_link_libraries(week4 PRIVATE OpenGL::GL glfw glm::glm)

add_executable(week3
    week3/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week3 PRIVATE
    external/glad/include
)

target_link_libraries(week3 PRIVATE OpenGL::GL glfw glm::glm)

add_executable(week2
    week2/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week2 PRIVATE
    external/glad/include
)

target_link_libraries(week2 PRIVATE OpenGL::GL glfw glm::glm)


add_executable(week5
    week5/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week5 PRIVATE
    external/glad/include
)

target_link_libraries(week5 PRIVATE OpenGL::GL glfw glm::glm)

add_executable(week9
    week9/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week9 PRIVATE
    external/glad/include
)

target_link_libraries(week9 PRIVATE OpenGL::GL glfw glm::glm)


add_executable(week1
    week1/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week1 PRIVATE
    external/glad/include
)

target_link_libraries(week1 PRIVATE OpenGL::GL glfw glm::glm)

add_executable(week6
    week6/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week6 PRIVATE external/glad/include)

target_link_libraries(week6 PRIVATE OpenGL::GL glfw glm::glm)

add_executable(week10
    week10/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week10 PRIVATE external/glad/include)

target_link_libraries(week10 PRIVATE OpenGL::GL glfw glm::glm)
add_executable(week11
    week11/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week11 PRIVATE external/glad/include external/stb)

target_link_libraries(week11 PRIVATE OpenGL::GL glfw glm::glm)

target_compile_definitions(week11 PRIVATE
    ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/week11/assets"
)

add_executable(week12
    week12/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week12 PRIVATE external/glad/include external/stb)

target_link_libraries(week12 PRIVATE OpenGL::GL glfw glm::glm)

target_compile_definitions(week12 PRIVATE
    ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/week12/assets"
)

add_executable(week13
    week13/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week13 PRIVATE external/glad/include external/stb)

target_link_libraries(week13 PRIVATE OpenGL::GL glfw glm::glm)

target_compile_definitions(week13 PRIVATE
    ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/week13/assets"
)

add_executable(week14
    week14/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week14 PRIVATE external/glad/include external/stb)

target_link_libraries(week14 PRIVATE OpenGL::GL glfw glm::glm)

target_compile_definitions(week14 PRIVATE
    ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/week14/assets"
)

add_executable(week14-srs
    week14-srs/main.cpp
    external/glad/src/gl.c
)

target_include_directories(week14-srs PRIVATE external/glad/include external/stb)

target_link_libraries(week14-srs PRIVATE OpenGL::GL glfw glm::glm)

target_compile_definitions(week14-srs PRIVATE
    ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/week14-srs/assets"
)
