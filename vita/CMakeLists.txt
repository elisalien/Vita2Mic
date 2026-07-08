cmake_minimum_required(VERSION 3.10)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
  else()
    message(FATAL_ERROR "Definir VITASDK (voir README_BUILD.md)")
  endif()
endif()

project(Vita2MIC C)

include("${VITASDK}/share/vita.cmake" OPTIONAL)

set(VITA_APP_NAME  "Vita2MIC")
set(VITA_TITLEID   "VMIC00001")
set(VITA_VERSION   "01.00")

set(CMAKE_C_STANDARD 11)
add_compile_options(-Wall -Wextra -O2)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../protocol)

add_executable(${PROJECT_NAME}
  src/main.c
  src/audio.c
  src/net.c
  src/transport.c
  src/transport_wifi.c
  src/config.c
  src/config_json.c
  src/json.c
  src/storage.c
  src/httpd.c
  src/ui.c
)

target_link_libraries(${PROJECT_NAME}
  vita2d
  SceDisplay_stub
  SceGxm_stub
  SceCtrl_stub
  SceCommonDialog_stub
  SceNet_stub
  SceNetCtl_stub
  SceSysmodule_stub
  ScePgf_stub
  SceAppMgr_stub
  SceAudioIn_stub
  SceRtc_stub
  m
)

vita_create_self(${PROJECT_NAME}.self ${PROJECT_NAME})
vita_create_vpk(${PROJECT_NAME}.vpk ${VITA_TITLEID} ${PROJECT_NAME}.self
  VERSION ${VITA_VERSION}
  NAME ${VITA_APP_NAME}
  FILE sce_sys/icon0.png sce_sys/icon0.png
  FILE sce_sys/pic0.png sce_sys/pic0.png
  FILE sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
  FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
  FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
)
