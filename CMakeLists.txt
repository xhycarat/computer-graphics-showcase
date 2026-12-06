cmake_minimum_required(VERSION 3.21)
project(ComputerGraphicsShowcase LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(Freetype REQUIRED)
find_package(GLUT REQUIRED)

add_library(glad STATIC third_party/glad/glad.c)
target_include_directories(glad PUBLIC third_party/glad/include)
if(CMAKE_DL_LIBS)
    target_link_libraries(glad PRIVATE ${CMAKE_DL_LIBS})
endif()

add_executable(mesh_viewer mesh-viewer/main.cpp)
target_include_directories(mesh_viewer PRIVATE third_party/stb)
target_link_libraries(mesh_viewer PRIVATE glad glfw glm::glm assimp::assimp Freetype::Freetype)
add_custom_command(TARGET mesh_viewer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/mesh-viewer/assets"
        "$<TARGET_FILE_DIR:mesh_viewer>/assets")

add_executable(motion_paths motion-paths/main.cpp)
target_link_libraries(motion_paths PRIVATE glad glfw glm::glm)
target_compile_definitions(motion_paths PRIVATE GLM_ENABLE_EXPERIMENTAL)

add_executable(cpu_ray_tracer cpu-ray-tracer/main.cpp)
target_link_libraries(cpu_ray_tracer PRIVATE GLUT::GLUT OpenGL::GL OpenGL::GLU)

if(MSVC)
    foreach(target IN ITEMS mesh_viewer motion_paths cpu_ray_tracer)
        target_compile_options(${target} PRIVATE /utf-8)
    endforeach()
endif()
