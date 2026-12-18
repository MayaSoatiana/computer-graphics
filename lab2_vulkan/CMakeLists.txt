cmake_minimum_required(VERSION 3.24)
project(tor_lab2 LANGUAGES C CXX)
include(FetchContent)

find_package(Vulkan REQUIRED COMPONENTS glslc)
set(GLFW_LIBRARY_TYPE STATIC)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

# Versions from the teacher's starter repository.
FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.5.1 GIT_SHALLOW TRUE)
FetchContent_Declare(vk-bootstrap GIT_REPOSITORY https://github.com/charles-lunarg/vk-bootstrap.git GIT_TAG v1.4.321 GIT_SHALLOW TRUE)
FetchContent_Declare(VulkanMemoryAllocator GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git GIT_TAG v3.4.0 GIT_SHALLOW TRUE)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.92.9 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glfw vk-bootstrap VulkanMemoryAllocator imgui)

add_executable(tor_lab2
    source/main.cpp source/graphics_internal.cpp source/application.cpp
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp)
target_compile_features(tor_lab2 PRIVATE cxx_std_20)
target_compile_definitions(tor_lab2 PRIVATE TOR_SHADER_DIR="${CMAKE_CURRENT_BINARY_DIR}/shaders")
set_target_properties(tor_lab2 PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(tor_lab2 PRIVATE ${imgui_SOURCE_DIR})
target_link_libraries(tor_lab2 PRIVATE glfw Vulkan::Vulkan vk-bootstrap::vk-bootstrap GPUOpen::VulkanMemoryAllocator)
if(WIN32)
    target_compile_definitions(tor_lab2 PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()
if(MSVC)
    target_compile_options(tor_lab2 PRIVATE /utf-8)
    set_property(TARGET tor_lab2 PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:tor_lab2>")
endif()

# Compile GLSL to SPIR-V, then copy next to the executable on every build.
set(shader_outputs)
foreach(shader lab2.vert lab2.frag)
    set(input "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${shader}")
    set(output "${CMAKE_CURRENT_BINARY_DIR}/shaders/${shader}.spv")
    add_custom_command(OUTPUT "${output}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/shaders"
        COMMAND Vulkan::glslc --target-env=vulkan1.1 "${input}" -o "${output}"
        DEPENDS "${input}" VERBATIM)
    list(APPEND shader_outputs "${output}")
endforeach()
add_custom_target(tor_shaders ALL DEPENDS ${shader_outputs})
add_custom_target(copy_tor_shaders ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:tor_lab2>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${shader_outputs} "$<TARGET_FILE_DIR:tor_lab2>/shaders"
    VERBATIM)
add_dependencies(tor_lab2 tor_shaders)
add_dependencies(copy_tor_shaders tor_lab2 tor_shaders)

include(CTest)
if(BUILD_TESTING)
    add_executable(tor_mesh_test tests/mesh_test.cpp)
    target_compile_features(tor_mesh_test PRIVATE cxx_std_20)
    target_include_directories(tor_mesh_test PRIVATE source)
    add_test(NAME tor_mesh COMMAND tor_mesh_test)
endif()
