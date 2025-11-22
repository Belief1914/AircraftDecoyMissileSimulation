cmake_minimum_required(VERSION 3.15)
project(AircraftDecoyMissileSimulation VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置输出目录
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 平台特定设置
if(WIN32)
    add_definitions(-DWIN32 -D_WINDOWS)
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
elseif(APPLE)
    add_definitions(-DMACOSX)
    find_library(COCOA_LIBRARY Cocoa)
    find_library(OPENGL_LIBRARY OpenGL)
elseif(UNIX)
    add_definitions(-DLINUX)
    find_package(X11 REQUIRED)
endif()

# 查找OpenGL
find_package(OpenGL REQUIRED)
set(FREEGLUT_BUILD_SHARED_LIBS OFF CACHE BOOL "Build Freeglut as a static libary")
add_subdirectory(external/freeglut)

# 包含目录
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/external/imgui)
include_directories(${CMAKE_SOURCE_DIR}/external/imgui/backends)
include_directories(${CMAKE_SOURCE_DIR}/external/freeglut/include)

# 添加imgui源文件[citation:5][citation:9]
file(GLOB IMGUI_SOURCES
    "${CMAKE_SOURCE_DIR}/external/imgui/*.cpp"
    "${CMAKE_SOURCE_DIR}/external/imgui/backends/imgui_impl_glut.cpp"
    "${CMAKE_SOURCE_DIR}/external/imgui/backends/imgui_impl_opengl2.cpp"
)

# 添加项目源文件
set(SOURCES
    src/main.cpp
    src/SimulationSystem.cpp
    src/Visualizer.cpp
    src/version.cpp
    ${IMGUI_SOURCES}
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES})

# 链接库[citation:3]
if(WIN32)
    target_link_libraries(${PROJECT_NAME} 
        opengl32 
        glu32 
        freeglut_static
    )
elseif(APPLE)
    target_link_libraries(${PROJECT_NAME} 
        ${COCOA_LIBRARY}
        ${OPENGL_LIBRARY}
        "-framework GLUT"
        freeglut_static
    )
elseif(UNIX)
    target_link_libraries(${PROJECT_NAME} 
        ${X11_LIBRARIES}
        GL
        GLU
        glut
        freeglut_static
    )
endif()

# 编译定义
target_compile_definitions(${PROJECT_NAME} PRIVATE 
    _USE_MATH_DEFINES
    IMGUI_DISABLE_OBSOLETE_FUNCTIONS
    FREEGLUT_STATIC 
)

# 安装目标
install(TARGETS ${PROJECT_NAME} DESTINATION bin)