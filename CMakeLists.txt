cmake_minimum_required(VERSION 3.10)
project(WaterWavePackets)

if(MSVC)
    add_compile_options(/utf-8)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
    add_compile_definitions(WIN32_LEAN_AND_MEAN)
    add_compile_definitions(NOMINMAX) 
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ==========================================
# 1. 配置 GLFW (窗口系统)
# ==========================================
# 这一步会自动编译 lib/glfw 下的源码
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(lib/glfw)

# ==========================================
# 2. 配置 GLM (数学库)
# ==========================================
# GLM 是纯头文件库，只需要包含路径
include_directories(lib/glm)

# ==========================================
# 3. 配置 GLAD (OpenGL 加载器)
# ==========================================
# 我们手动创建一个库 target 来编译 glad.c
add_library(glad STATIC lib/glad/src/glad.c)
target_include_directories(glad PUBLIC lib/glad/include)

# ==========================================
# 4. 项目配置
# ==========================================
# 包含项目头文件
include_directories(include)

# 源文件列表
set(SOURCES
    src/main.cpp
    src/WaveSimulator.cpp
    src/WaterMesh.cpp
    src/Shader.cpp
    src/Camera.cpp
    src/Skybox.cpp
    src/Texture.cpp
    src/DebugVisualizer.cpp
    src/Model.cpp
    src/Environment.cpp
)

# 生成可执行文件
add_executable(${PROJECT_NAME} ${SOURCES})

# ==========================================
# 5. 链接库
# ==========================================
# 链接刚才创建的 glad 库和 glfw 库 (glfw 源码编译出的 target 名字叫 glfw)
if(UNIX AND NOT APPLE)
    target_link_libraries(${PROJECT_NAME} glfw glad GL dl pthread)
else()
    # Windows
    target_link_libraries(${PROJECT_NAME} glfw glad opengl32)
endif()

# ==========================================
# 6. 后处理：复制 Shader
# ==========================================
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/shaders
    ${CMAKE_BINARY_DIR}/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/resources
    ${CMAKE_BINARY_DIR}/resources
    COMMENT "Copying shaders and resources..."
)