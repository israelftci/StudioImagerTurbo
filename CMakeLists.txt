# Creado por Israel Torres
# El día 26/11/2026 17:07
# Ciudad de México
# alientostd@gmail.com
#
# Studio Imager Turbo
# Construcción de los dos formatos: VST3 y CLAP.

cmake_minimum_required(VERSION 3.25)

project(StudioImagerTurbo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-Os -DNDEBUG")

set(IMAGER_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(IMAGER_DEPENDENCIAS ${CMAKE_CURRENT_SOURCE_DIR}/../Dependencias)
set(IMAGER_CLAP ${IMAGER_DEPENDENCIAS}/clap)
set(IMAGER_VST3 ${IMAGER_DEPENDENCIAS}/vst3sdk)

set(IMAGER_FUENTES
    ${IMAGER_ROOT}/StudioImagerTurbo.h
    ${IMAGER_ROOT}/StudioImagerTurboProc.cpp)

# ---------------------------------------------------------------------------
# CLAP
# ---------------------------------------------------------------------------
add_library(StudioImagerTurboCLAP SHARED
    ${IMAGER_FUENTES}
    ${IMAGER_ROOT}/StudioImagerTurboCLAP.cpp)

target_include_directories(StudioImagerTurboCLAP PRIVATE
    ${IMAGER_ROOT}
    ${IMAGER_CLAP}/include)

target_compile_options(StudioImagerTurboCLAP PRIVATE
    -fvisibility=hidden
    -fno-exceptions
    -fno-rtti)

set_target_properties(StudioImagerTurboCLAP PROPERTIES
    OUTPUT_NAME "StudioImagerTurbo"
    PREFIX ""
    SUFFIX ".clap")

# Modificado por Israel Torres
# El día 26/11/2026 17:45
# Ciudad de México
# alientostd@gmail.com
#
# Se retiran los símbolos internos para dejar el binario lo más pequeño posible.
target_link_options(StudioImagerTurboCLAP PRIVATE -s)

# ---------------------------------------------------------------------------
# VST3
# ---------------------------------------------------------------------------
set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_WAYLAND_SUPPORT OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_AUV2_BUILDS OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_IOS_TARGETS OFF CACHE BOOL "" FORCE)

add_subdirectory(${IMAGER_VST3} ${CMAKE_BINARY_DIR}/vst3sdk)

smtg_add_vst3plugin(StudioImagerTurboVST3
    PACKAGE_NAME "Studio Imager Turbo"
    SOURCES_LIST
        ${IMAGER_FUENTES}
        ${IMAGER_ROOT}/StudioImagerTurboVST3.cpp
        ${IMAGER_VST3}/public.sdk/source/main/linuxmain.cpp
        ${IMAGER_VST3}/public.sdk/source/vst/vstsinglecomponenteffect.cpp)

target_include_directories(StudioImagerTurboVST3 PRIVATE ${IMAGER_ROOT})

target_link_libraries(StudioImagerTurboVST3 PRIVATE sdk)
