include_directories(${CODE_DIR})
if(NOT PS4)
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
  ../ps4/user_mem.c
  ../ps4/ps4_sys.c
  ../ps4/ps4_platform.c
  ../ps4/net_ps4.c
  ../playstation/ps_shared.c
  ../playstation/ps_input.c
  ../playstation/ps_snd.c
  cl_assist.c
  ../input/con_osk.c
  ../asm/snapvector.c
  ../asm/ftola.c
  ../renderercommon/puff.c
)

set(PS_NATIVE_LD "${OO_PS4_TOOLCHAIN}/bin/linux/ld.lld")
set(PS_NATIVE_OBJCOPY "/usr/bin/objcopy")
include(${ROOT_DIR}/cmake/playstation_native_vm.cmake)

file(GLOB PS4_QAGAME_SRCS "${CODE_DIR}/game/*.c")
list(APPEND PS4_QAGAME_SRCS "${CODE_DIR}/qcommon/q_math.c" "${CODE_DIR}/qcommon/q_shared.c")
ps_add_native_module("${CODE_DIR}/ps4" "${OO_PS4_TOOLCHAIN}/bin/linux" qagame QAGAME "${CODE_DIR}/game" ${PS4_QAGAME_SRCS})

file(GLOB PS4_CGAME_SRCS "${CODE_DIR}/cgame/*.c")
list(APPEND PS4_CGAME_SRCS
  "${CODE_DIR}/game/bg_misc.c"
  "${CODE_DIR}/game/bg_pmove.c"
  "${CODE_DIR}/game/bg_slidemove.c"
  "${CODE_DIR}/game/bg_lib.c"
  "${CODE_DIR}/qcommon/q_math.c"
  "${CODE_DIR}/qcommon/q_shared.c"
)
ps_add_native_module("${CODE_DIR}/ps4" "${OO_PS4_TOOLCHAIN}/bin/linux" cgame CGAME "${CODE_DIR}/cgame" ${PS4_CGAME_SRCS})

file(GLOB PS4_UI_SRCS "${CODE_DIR}/ui/*.c")
list(APPEND PS4_UI_SRCS
  "${CODE_DIR}/game/bg_misc.c"
  "${CODE_DIR}/game/bg_lib.c"
  "${CODE_DIR}/qcommon/q_math.c"
  "${CODE_DIR}/qcommon/q_shared.c"
)
ps_add_native_module("${CODE_DIR}/ps4" "${OO_PS4_TOOLCHAIN}/bin/linux" ui UI "${CODE_DIR}/ui" ${PS4_UI_SRCS})

list(APPEND SRCS ${PS_qagame_NATIVE_OBJ} ${PS_cgame_NATIVE_OBJ} ${PS_ui_NATIVE_OBJ})
