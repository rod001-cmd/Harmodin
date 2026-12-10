# SPDX-License-Identifier: GPL-3.0-only
# Harmodin VST3 : l'Harmodin du FM-1 en instrument VST3 (voir plugin/README.md).
#   cmake -S plugin -B build/vst3 -DVST3_SDK_ROOT=/chemin/vers/vst3sdk -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/vst3 --config Release
cmake_minimum_required(VERSION 3.25)

set(HM_ROOT ${CMAKE_CURRENT_LIST_DIR}/..)
file(READ ${HM_ROOT}/firmware.json HM_FW)
string(JSON HM_VERSION GET ${HM_FW} version)
string(JSON HM_NAME GET ${HM_FW} name)

if(NOT VST3_SDK_ROOT)
  message(FATAL_ERROR "VST3_SDK_ROOT : le dossier du SDK VST 3 (github.com/steinbergmedia/vst3sdk, licence MIT)")
endif()
set(vst3sdk_SOURCE_DIR ${VST3_SDK_ROOT})
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
option(SMTG_ENABLE_VST3_HOSTING_EXAMPLES "" OFF)
set(SMTG_ENABLE_VSTGUI_SUPPORT ON CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)

project(HarmodinVST3 VERSION ${HM_VERSION}.0 LANGUAGES C CXX)
add_subdirectory(${vst3sdk_SOURCE_DIR} ${PROJECT_BINARY_DIR}/vst3sdk)
smtg_enable_vst3_sdk()

# ---- le coeur : le firmware tel quel, avec la plateforme de l'emulateur (platform/web.c)
file(GLOB HM_SOURCES ${HM_ROOT}/src/cp_*.c ${HM_ROOT}/src/dx7*.c)
add_library(harmodin_core STATIC ${HM_ROOT}/platform/web.c ${HM_ROOT}/src/main.c ${HM_SOURCES})
target_include_directories(harmodin_core PRIVATE ${HM_ROOT}/platform ${HM_ROOT}/platform/hal ${HM_ROOT}/platform/src
                                                 ${HM_ROOT}/platform/gen)
target_compile_definitions(harmodin_core PRIVATE FOMA_HOST_LIBC=1 APP_NAME="${HM_NAME}"
  APP_VER="${HM_VERSION}" FOMA_USB_AUDIO=1 FOMA_TRS_MIDI=1 FOMA_MIDI_CLOCK=1 FOMA_BLUETOOTH=1 FOMA_BIG_SCREEN=1
  FOMA_MVAVE=0)
target_compile_options(harmodin_core PRIVATE -fno-builtin -w)
set_target_properties(harmodin_core PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)

# ---- le plugin
smtg_add_vst3plugin(Harmodin source/hm_plugin.cpp source/panel.c source/panel.h
  ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp)
target_include_directories(Harmodin PRIVATE source ${HM_ROOT}/platform/gen)
target_compile_definitions(Harmodin PRIVATE HM_VERSION_STR="${HM_VERSION}")
target_compile_features(Harmodin PUBLIC cxx_std_17)
target_link_libraries(Harmodin PRIVATE sdk vstgui_support harmodin_core)
if(SMTG_MAC)
  smtg_target_set_bundle(Harmodin BUNDLE_IDENTIFIER io.github.rod001-cmd.harmodin COMPANY_NAME "Harmodin")
endif()
