cmake_minimum_required(VERSION 3.6)

set(APP_NAME MyCardGame_New2)
project(${APP_NAME})

set(CMAKE_DISABLE_PRECOMPILE_HEADERS ON)

set(COCOS2DX_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cocos2d)

if(NOT DEFINED BUILD_ENGINE_DONE)
    set(CMAKE_MODULE_PATH ${COCOS2DX_ROOT_PATH}/cmake/Modules/)
    include(CocosBuildSet)
    add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos ${ENGINE_BINARY_PATH}/cocos/core)
endif()

# 只需要这两个文件
set(GAME_SOURCE
    Classes/AppDelegate.cpp
    Classes/HelloWorldScene.cpp
)

set(GAME_HEADER
    Classes/AppDelegate.h
    Classes/HelloWorldScene.h
)

# Windows 平台添加 main.cpp
if(WINDOWS)
    list(APPEND GAME_SOURCE proj.win32/main.cpp)
    list(APPEND GAME_HEADER proj.win32/main.h proj.win32/resource.h)
endif()

set(all_code_files ${GAME_SOURCE} ${GAME_HEADER})

add_executable(${APP_NAME} WIN32 ${all_code_files})

target_link_libraries(${APP_NAME} cocos2d)

target_include_directories(${APP_NAME}
    PRIVATE Classes
    PRIVATE ${COCOS2DX_ROOT_PATH}/cocos/audio/include
)

if(WINDOWS)
    target_sources(${APP_NAME} PRIVATE proj.win32/game.rc)
endif()

setup_cocos_app_config(${APP_NAME})

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${APP_NAME})