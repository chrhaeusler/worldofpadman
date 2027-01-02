if(NOT VITA)
  return()
endif()
target_compile_definitions(${PROJECT_NAME} PRIVATE BOTLIB USE_CODEC_VORBIS)
set_target_properties(${PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
target_include_directories(${PROJECT_NAME} PRIVATE "${VITASDK}/arm-vita-eabi/include")
target_link_libraries(${PROJECT_NAME}
  vitaGL vitashark SceShaccCgExt mathneon
  vorbisfile vorbis ogg jpeg png z
  SceAppMgr_stub SceAppUtil_stub SceAudio_stub SceAudioIn_stub
  SceCommonDialog_stub SceCtrl_stub SceDisplay_stub SceGxm_stub
  SceKernelDmacMgr_stub SceLibKernel_stub SceMotion_stub
  SceNet_stub SceNetCtl_stub ScePgf_stub ScePower_stub
  SceRtc_stub SceShaccCg_stub SceTouch_stub taihen_stub
  -Wl,--whole-archive SceSysmodule_stub -Wl,--no-whole-archive
  stdc++ pthread m c
)
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND "${VITASDK}/bin/vita-elf-create" "$<TARGET_FILE:${PROJECT_NAME}>" "${CMAKE_BINARY_DIR}/wop.velf"
  COMMAND "${VITASDK}/bin/vita-make-fself" -s "${CMAKE_BINARY_DIR}/wop.velf" "${CMAKE_BINARY_DIR}/eboot.bin"
  COMMAND "${VITASDK}/bin/vita-mksfoex" -d ATTRIBUTE2=12 -s TITLE_ID=WOPV00001 -s APP_VER=01.00 "World of Padman" "${CMAKE_BINARY_DIR}/param.sfo"
  COMMAND "${VITASDK}/bin/vita-pack-vpk" -s "${CMAKE_BINARY_DIR}/param.sfo" -b "${CMAKE_BINARY_DIR}/eboot.bin" -a "${CMAKE_SOURCE_DIR}/misc/psvita/icon0.png=sce_sys/icon0.png" -a "${CMAKE_SOURCE_DIR}/misc/psvita/livearea/contents/bg.png=sce_sys/livearea/contents/bg.png" -a "${CMAKE_SOURCE_DIR}/misc/psvita/livearea/contents/startup.png=sce_sys/livearea/contents/startup.png" -a "${CMAKE_SOURCE_DIR}/misc/psvita/livearea/contents/template.xml=sce_sys/livearea/contents/template.xml" "${CMAKE_BINARY_DIR}/wop-vita.vpk"
  COMMENT "Creating PS Vita eboot.bin & wop-vita.vpk"
)
