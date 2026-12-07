find_package(GLEW REQUIRED)

if(POLICY CMP0072)
    cmake_policy(SET CMP0072 NEW)
endif()
find_package(OpenGL REQUIRED)

# The bundled SFML binaries target 64-bit x86 Linux.
set(bundled_sfml_path)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(bundled_sfml_path PATHS "${CMAKE_CURRENT_LIST_DIR}/../extlib/SFML-2.6.2")
endif()
find_package(SFML 2.6 REQUIRED CONFIG COMPONENTS graphics ${bundled_sfml_path})
unset(bundled_sfml_path)
