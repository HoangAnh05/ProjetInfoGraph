cmake_minimum_required(VERSION 3.5)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
    message(FATAL_ERROR "Configure CMake in a separate build directory.")
endif()

#==========================================
#Project name
#==========================================
project(sfmlGraphicsPipeline-example)

#==========================================
#Building options
#==========================================
if (UNIX)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++0x -fopenmp")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -DDEBUG")
elseif(WIN32)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++0x -static-libgcc -static-libstdc++ -fopenmp")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -static-libgcc -static-libstdc++ -DDEBUG")
endif()
#==========================================
#Dependencies
#==========================================

#SFML GRAPHICS PIPELINE
include("../sfmlGraphicsPipeline/cmake/GraphicsDependencies.cmake")
get_filename_component(SFML_GRAPHICS_ASSET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../sfmlGraphicsPipeline" ABSOLUTE)

set(SFML_GRAPHICS_PIPELINE_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../sfmlGraphicsPipeline/include/" CACHE PATH "sfml graphics pipeline")
include_directories(${SFML_GRAPHICS_PIPELINE_INCLUDE_DIRS})
set(SFML_GRAPHICS_PIPELINE_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/../sfmlGraphicsPipeline/build/libSFML_GRAPHICS_PIPELINE.a" CACHE FILEPATH "path to sfml graphics pipeline library")

#GLM Libraries
set(GLM_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../sfmlGraphicsPipeline/extlib/glm-0.9.7.1" CACHE PATH "glm")
include_directories(${GLM_INCLUDE_DIRS})

#==============================================
#Project sources : src, exe
#==============================================
# Find all the cpp files in sampleProject
file(GLOB SOURCE_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp" )

# For each of them define executable and link the libraries (sfmlGraphicsPipeline, OpenGL)
foreach( SOURCE_PATH IN LISTS SOURCE_PATHS)
    file(RELATIVE_PATH SOURCE_NAME ${CMAKE_CURRENT_SOURCE_DIR} ${SOURCE_PATH})
    get_filename_component(EXECUTABLE_NAME ${SOURCE_NAME} NAME_WE)
    add_executable(${EXECUTABLE_NAME} ${SOURCE_NAME})
    target_compile_definitions(${EXECUTABLE_NAME} PRIVATE SFML_GRAPHICS_ASSET_DIR="${SFML_GRAPHICS_ASSET_DIR}")
    target_link_libraries(${EXECUTABLE_NAME} "${SFML_GRAPHICS_PIPELINE_LIBRARIES}" sfml-graphics GLEW::GLEW ${OPENGL_LIBRARIES})
    if(UNIX)
        target_link_libraries(${EXECUTABLE_NAME} m)
    endif()
endforeach()

target_sources(testing PRIVATE scenes/UnderwaterEnvironment.cpp scenes/BranchScenes.cpp scenes/SwimmingTentacles.cpp)

# Uncomment to compile in debug mode
# so you can have access to glcheck(...) macro
set(CMAKE_BUILD_TYPE "Debug")
message( "The build type is set to " ${CMAKE_BUILD_TYPE})
