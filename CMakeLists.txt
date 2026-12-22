cmake_minimum_required(VERSION 3.30)

set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "0e5b6991-d74f-4b3d-a41c-cf096e0b2508")

project(sui CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF) # GNU拡張を無効化（標準準拠）
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Vulkan REQUIRED)
find_package(glfw3 REQUIRED)
find_program(GLSLC_EXECUTABLE glslc)
find_package(glm REQUIRED)

add_library(sui INTERFACE)
add_library(sui::sui ALIAS sui)

target_include_directories(sui INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

include(FetchContent)

FetchContent_Declare(
    hgn
    GIT_REPOSITORY https://github.com/yahagikimuthi/hgn.git
    GIT_TAG main
)
FetchContent_MakeAvailable(hgn)

FetchContent_Declare(
    akr
    GIT_REPOSITORY https://github.com/yahagikimuthi/akr.git
    GIT_TAG v2.4.0
)
FetchContent_MakeAvailable(akr)

FetchContent_Declare(
    tracy
    GIT_REPOSITORY https://github.com/wolfpld/tracy.git
    GIT_TAG v0.11.1
    GIT_SHALLOW TRUE
    GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(tracy)

FetchContent_Declare(
    sbwi
    GIT_REPOSITORY https://github.com/yahagikimuthi/sbwi.git
    GIT_TAG v1.0.0
)
FetchContent_MakeAvailable(sbwi)

target_link_libraries(sui INTERFACE
    Vulkan::Vulkan
    glfw
    glm::glm
    hgn::hgn
    akr::akr
    Tracy::TracyClient
    sbwi::sbwi
)

if(PROJECT_IS_TOP_LEVEL)
    add_library(project_warnings INTERFACE)
    target_compile_options(project_warnings INTERFACE
        -Wall
        -Werror
        -Wextra
        -Wshadow
        -Wconversion
        -Wsign-conversion
        -Wpedantic
        -Wunreachable-code
        -Wimplicit-fallthrough
        -Wnoexcept
        -Wpessimizing-move
        -fcf-protection
        -mtune=native
        -march=native
        -flto
        -fcontracts
        $<$<CONFIG:Release>:-O2>
        $<$<CONFIG:Debug>:-O0>
        $<$<CONFIG:Debug>:-D_GLIBCXX_DEBUG>
        $<$<CONFIG:Debug>:-D_GLIBCXX_ASSERTIONS>
        $<$<CONFIG:Debug>:-D_FORTIFY_SOURCE=2>
        $<$<CONFIG:Debug>:-fstack-protector-strong>
        $<$<CONFIG:Debug>:-fstack-clash-protection>
        $<$<CONFIG:Debug>:-fsanitize=address,undefined,float-divide-by-zero,float-cast-overflow>
        $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
    )
        target_link_options(project_warnings INTERFACE
        -fcontracts
        $<$<CONFIG:Debug>:-fsanitize=address,undefined,float-divide-by-zero,float-cast-overflow>
    )

    file(GLOB_RECURSE MAIN_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

    add_executable(main.exe)
    target_sources(main.exe PRIVATE ${MAIN_SOURCES})
    target_link_libraries(main.exe PRIVATE
        sui
        project_warnings
    )
    target_compile_definitions(main.exe PRIVATE
        GLM_FORCE_DEPTH_ZERO_TO_ONE
        GLFW_INCLUDE_VULKAN
    )
endif()