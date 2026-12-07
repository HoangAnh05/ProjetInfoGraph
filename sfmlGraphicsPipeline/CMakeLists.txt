cmake_minimum_required(VERSION 3.5)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
    message(FATAL_ERROR "Configure CMake in a separate build directory.")
endif()

#==========================================
#Project name
#==========================================
project(sfmlGraphicsPipeline)

#==========================================
#Building options
#==========================================
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++0x -fopenmp")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -DDEBUG")

#==========================================
#Dependencies
#==========================================

#ITSELF
include_directories(include)

#GLM Libraries
set(GLM_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/extlib/glm-0.9.7.1" CACHE PATH "glm")
include_directories(${GLM_INCLUDE_DIRS})

#TINYOBJLOADER Libraries
set(TINYOBJLOADER_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/extlib/tinyobjloader/" CACHE PATH "tinyobjloader")
include_directories(${TINYOBJLOADER_INCLUDE_DIRS})

include("cmake/GraphicsDependencies.cmake")

#==============================================
#Project sources : src, include, shader, exe
#==============================================
file(
    GLOB_RECURSE
    HEADER_FILES
    include/*.hpp
    )

file(
    GLOB_RECURSE
    SOURCE_FILES
    src/*.cpp
    )
    
file(
    GLOB_RECURSE
    SHADER_FILES
    shaders/*.glsl
    )

#==============================================
#Project library 
#==============================================
add_library(SFML_GRAPHICS_PIPELINE ${HEADER_FILES} ${SOURCE_FILES} ${SHADER_FILES})
target_link_libraries(SFML_GRAPHICS_PIPELINE PUBLIC sfml-graphics GLEW::GLEW ${OPENGL_LIBRARIES})

# Uncomment to compile in debug mode
# so you can have access to glcheck(...) macro
set(CMAKE_BUILD_TYPE "Debug")
message( "The build type is set to " ${CMAKE_BUILD_TYPE})
