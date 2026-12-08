cmake_minimum_required(VERSION 3.16)

set(APP_NAME TimedRestaurant)
project(${APP_NAME} LANGUAGES C CXX)

option(BUILD_GAME "Build Cocos2d-x game executable" ON)
option(BUILD_TESTS "Build pure C++ core logic unit tests" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ==============================================================================
# 1. Pure C++ Core Logic Library (Zero Cocos2d-x dependency)
# ==============================================================================
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.cpp")
file(GLOB CORE_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.h")

# 源码统一为 UTF-8（见 .editorconfig）。显式告知 MSVC，避免中文注释被按
# 本地代码页(936)解析而触发 C4819，以及个别字符被误判成行连接符的问题。
if(MSVC)
    add_compile_options(/utf-8)
endif()

if(CORE_SOURCES)
    add_library(restaurant_core STATIC ${CORE_SOURCES} ${CORE_HEADERS})
else()
    add_library(restaurant_core INTERFACE)
endif()

if(CORE_SOURCES)
    target_include_directories(restaurant_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_features(restaurant_core PUBLIC cxx_std_17)
    if(MSVC)
        target_compile_options(restaurant_core PUBLIC /std:c++17)
    else()
        target_compile_options(restaurant_core PUBLIC -std=c++17)
    endif()
else()
    target_include_directories(restaurant_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_features(restaurant_core INTERFACE cxx_std_17)
    if(MSVC)
        target_compile_options(restaurant_core INTERFACE /std:c++17)
    else()
        target_compile_options(restaurant_core INTERFACE -std=c++17)
    endif()
endif()

# ==============================================================================
# 2. Cocos2d-x Game Executable
# ==============================================================================
if(BUILD_GAME)
    if(NOT DEFINED COCOS2DX_ROOT_PATH)
        set(COCOS2DX_ROOT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/third_party/cocos2d")
    endif()


    if(NOT EXISTS "${COCOS2DX_ROOT_PATH}/cocos/CMakeLists.txt")
        message(FATAL_ERROR
            "Cocos2d-x 4.0 not found at ${COCOS2DX_ROOT_PATH}. "
            "Please follow README.md to download Cocos2d-x 4.0 or pass -DCOCOS2DX_ROOT_PATH=...")
    endif()

    # Disable unused Cocos2d-x modules to speed up compilation
    set(BUILD_CPP_EMPTY_TEST OFF CACHE BOOL "" FORCE)
    set(BUILD_CPP_TESTS OFF CACHE BOOL "" FORCE)
    set(BUILD_LUA_LIBS OFF CACHE BOOL "" FORCE)
    set(BUILD_JS_LIBS OFF CACHE BOOL "" FORCE)
    set(BUILD_EXTENSIONS OFF CACHE BOOL "" FORCE)

    set(CMAKE_MODULE_PATH "${COCOS2DX_ROOT_PATH}/cmake/Modules/")
    include(CocosBuildSet)
    add_subdirectory("${COCOS2DX_ROOT_PATH}/cocos" "${ENGINE_BINARY_PATH}/cocos/core")

    set(GAME_RES_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}/Resources")
    if(APPLE OR WINDOWS)
        cocos_mark_multi_resources(common_res_files RES_TO "Resources" FOLDERS "${GAME_RES_FOLDER}")
    endif()

    set(GAME_HEADER
        src/view/AppDelegate.h
        src/view/LevelCatalog.h
        src/view/LevelSelectScene.h
        src/view/MenuScene.h
        src/view/ResultScene.h
        src/view/GameScene.h
        src/view/HudLayer.h
    )
    set(GAME_SOURCE
        src/view/AppDelegate.cpp
        src/view/LevelSelectScene.cpp
        src/view/MenuScene.cpp
        src/view/ResultScene.cpp
        src/view/GameScene.cpp
        src/view/HudLayer.cpp
    )

    if(APPLE)
        # proj.mac/MacImeFix.mm uses the Objective-C++ TIS/Cocoa APIs.
        enable_language(OBJCXX)
    endif()

    if(APPLE AND MACOSX)
        set(APP_UI_RES proj.mac/Info.plist)
        list(APPEND GAME_SOURCE
            proj.mac/main.cpp
            proj.mac/MacImeFix.mm
            ${APP_UI_RES}
            ${common_res_files}
        )
   elseif(WINDOWS)
    list(APPEND GAME_SOURCE
        proj.win32/main.cpp
        ${common_res_files}
    )
endif()

# 加上这一行，防止 winsock.h 和 winsock2.h 冲突
add_compile_definitions(WIN32_LEAN_AND_MEAN)

# 生成可执行文件
add_executable(${APP_NAME} ${GAME_HEADER} ${GAME_SOURCE})

# 链接引擎、你写的核心逻辑库，以及网络库
target_link_libraries(${APP_NAME} cocos2d restaurant_core $<$<PLATFORM_ID:Windows>:ws2_32>)

# 包含必要的头文件路径
target_include_directories(${APP_NAME}
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/view"
    PRIVATE "${COCOS2DX_ROOT_PATH}/cocos/audio/include/"
)

    setup_cocos_app_config(${APP_NAME})
    if(APPLE AND MACOSX)
        target_link_libraries(${APP_NAME} "-framework Carbon" "-framework Cocoa")
        set_target_properties(${APP_NAME} PROPERTIES
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/proj.mac/Info.plist"
            RESOURCE "${APP_UI_RES}"
        )
    elseif(WINDOWS)
        cocos_copy_target_dll(${APP_NAME})
        cocos_get_resource_path(APP_RES_DIR ${APP_NAME})
        cocos_copy_target_res(${APP_NAME} LINK_TO ${APP_RES_DIR} FOLDERS "${GAME_RES_FOLDER}")
    endif()
endif()


    # 关闭预编译头，解决 precheader.pch 找不到的报错
    set(CMAKE_DISABLE_PRECOMPILE_HEADERS ON)

# ==============================================================================
# 3. Unit Tests (Pure C++, runs without graphics window)
# ==============================================================================
if(BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CoreLogicTests.cpp")
    enable_testing()
    add_executable(core_logic_tests tests/CoreLogicTests.cpp)
    target_link_libraries(core_logic_tests PRIVATE restaurant_core)
    add_test(NAME CoreLogicTests COMMAND core_logic_tests)
endif()
