if(NOT PS5)
  return()
endif()
list(REMOVE_ITEM SRCS
  ../sdl/sdl_input.c
  ../sdl/sdl_snd.c
  ../sys/sys_unix.c
  ../sys/con_tty.c
  ../sys/con_log.c
  ../sys/sys_main.c
  ../qcommon/vm_x86.c
  ../qcommon/vm_aarch64.c
  ../qcommon/vm_armv7l.c
  ../qcommon/vm_powerpc.c
  ../server/sv_discord.c
  ../server/sv_http.c
)
list(APPEND SRCS
  cl_assist.c
  ../ps5/ps5_sys.c
  ../playstation/ps_shared.c
  ../playstation/ps_input.c
  ../input/con_osk.c
  ../playstation/ps_snd.c
  ../ps5/platform.c
  ../renderercommon/puff.c
)
set_source_files_properties(${CODE_DIR}/qcommon/net_ip.c PROPERTIES COMPILE_DEFINITIONS
  "if_nametoindex=ps5q3_if_nametoindex;getnameinfo=ps5q3_getnameinfo;gai_strerror=ps5q3_gai_strerror;ioctl=ps5q3_ioctl;getaddrinfo=ps5q3_getaddrinfo;freeaddrinfo=ps5q3_freeaddrinfo")
set_source_files_properties(${CODE_DIR}/qcommon/common.c PROPERTIES COMPILE_DEFINITIONS
  "umask=ps5q3_umask")

include(${ROOT_DIR}/cmake/playstation_native_vm.cmake)

file(GLOB PS5_QAGAME_SRCS "${CODE_DIR}/game/*.c")
list(APPEND PS5_QAGAME_SRCS "${CODE_DIR}/qcommon/q_math.c" "${CODE_DIR}/qcommon/q_shared.c")
ps_add_native_module("${CODE_DIR}/ps5" "${PS5_PAYLOAD_SDK}/bin" qagame QAGAME "${CODE_DIR}/game" ${PS5_QAGAME_SRCS})

file(GLOB PS5_CGAME_SRCS "${CODE_DIR}/cgame/*.c")
list(APPEND PS5_CGAME_SRCS
  "${CODE_DIR}/game/bg_misc.c"
  "${CODE_DIR}/game/bg_pmove.c"
  "${CODE_DIR}/game/bg_slidemove.c"
  "${CODE_DIR}/game/bg_lib.c"
  "${CODE_DIR}/qcommon/q_math.c"
  "${CODE_DIR}/qcommon/q_shared.c"
)
ps_add_native_module("${CODE_DIR}/ps5" "${PS5_PAYLOAD_SDK}/bin" cgame CGAME "${CODE_DIR}/cgame" ${PS5_CGAME_SRCS})

file(GLOB PS5_UI_SRCS "${CODE_DIR}/ui/*.c")
list(APPEND PS5_UI_SRCS
  "${CODE_DIR}/game/bg_misc.c"
  "${CODE_DIR}/game/bg_lib.c"
  "${CODE_DIR}/qcommon/q_math.c"
  "${CODE_DIR}/qcommon/q_shared.c"
)
ps_add_native_module("${CODE_DIR}/ps5" "${PS5_PAYLOAD_SDK}/bin" ui UI "${CODE_DIR}/ui" ${PS5_UI_SRCS})

list(APPEND SRCS ${PS_qagame_NATIVE_OBJ} ${PS_cgame_NATIVE_OBJ} ${PS_ui_NATIVE_OBJ})

add_custom_command(
  OUTPUT "${CMAKE_BINARY_DIR}/code/renderer_vulkan/bintoc"
  COMMAND /usr/bin/cc -O2 "${CODE_DIR}/tools/bintoc.c" -o "${CMAKE_BINARY_DIR}/code/renderer_vulkan/bintoc"
  DEPENDS "${CODE_DIR}/tools/bintoc.c"
  COMMENT "Building host bintoc tool for Vulkan SPIR-V shaders"
)
add_custom_target(bintoc DEPENDS "${CMAKE_BINARY_DIR}/code/renderer_vulkan/bintoc")
