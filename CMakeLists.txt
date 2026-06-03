cmake_minimum_required(VERSION 3.20)

if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

project(physiks VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W3 /MP)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX GLM_ENABLE_EXPERIMENTAL)
else()
    add_compile_options(-Wall -Wextra -O2)
    add_compile_definitions(GLM_ENABLE_EXPERIMENTAL)
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(physiks ${SOURCES})

target_include_directories(physiks PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(physiks PRIVATE
    OpenGL::GL
    glfw
    glm::glm
    GLEW::GLEW
    imgui::imgui
    unofficial::sqlite3::sqlite3
)

# Copy shaders to build directory after build
add_custom_command(TARGET physiks POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:physiks>/shaders"
    COMMENT "Copying shaders..."
)
