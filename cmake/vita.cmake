include_directories(${CODE_DIR})
if(NOT VITA)
  return()
endif()
list(REMOVE_ITEM SRCS
  ../sdl/sdl_input.c
  ../sdl/sdl_snd.c
  ../sys/sys_unix.c
  ../sys/con_tty.c
  ../sys/con_log.c
  ../sys/sys_main.c
  ../qcommon/net_ip.c
  ../qcommon/vm_x86.c
  ../qcommon/vm_aarch64.c
  ../qcommon/vm_armv7l.c
  ../qcommon/vm_powerpc.c
  ../server/sv_discord.c
  ../server/sv_http.c
)
list(APPEND SRCS
  ../psvita/psvita_sys.c
  ../psvita/psvita_platform.c
  ../psvita/psvita_glimp.c
  ../psvita/net_psvita.c
  ../playstation/ps_shared.c
  ../playstation/ps_input.c
  ../playstation/ps_snd.c
  cl_assist.c
  ../input/con_osk.c
  ../asm/snapvector.c
  ../asm/ftola.c
  ../renderercommon/puff.c
)

set(PS_NATIVE_LD "${VITASDK}/bin/arm-vita-eabi-ld")
set(PS_NATIVE_OBJCOPY "${VITASDK}/bin/arm-vita-eabi-objcopy")
include(${ROOT_DIR}/cmake/playstation_native_vm.cmake)

file(GLOB VITA_QAGAME_SRCS "${CODE_DIR}/game/*.c")
list(APPEND VITA_QAGAME_SRCS "${CODE_DIR}/qcommon/q_math.c" "${CODE_DIR}/qcommon/q_shared.c")
ps_add_native_module("${CODE_DIR}/psvita" "${VITASDK}/bin" qagame QAGAME "${CODE_DIR}/game" ${VITA_QAGAME_SRCS})

file(GLOB VITA_CGAME_SRCS "${CODE_DIR}/cgame/*.c")
list(APPEND VITA_CGAME_SRCS
  "${CODE_DIR}/game/bg_misc.c"
  "${CODE_DIR}/game/bg_pmove.c"
  "${CODE_DIR}/game/bg_slidemove.c"
  "${CODE_DIR}/game/bg_lib.c"
  "${CODE_DIR}/qcommon/q_math.c"
  "${CODE_DIR}/qcommon/q_shared.c"
)
ps_add_native_module("${CODE_DIR}/psvita" "${VITASDK}/bin" cgame CGAME "${CODE_DIR}/cgame" ${VITA_CGAME_SRCS})

file(GLOB VITA_UI_SRCS "${CODE_DIR}/ui/*.c")
list(APPEND VITA_UI_SRCS
  "${CODE_DIR}/game/bg_misc.c"
  "${CODE_DIR}/game/bg_lib.c"
  "${CODE_DIR}/qcommon/q_math.c"
  "${CODE_DIR}/qcommon/q_shared.c"
)
ps_add_native_module("${CODE_DIR}/psvita" "${VITASDK}/bin" ui UI "${CODE_DIR}/ui" ${VITA_UI_SRCS})

list(APPEND SRCS ${PS_qagame_NATIVE_OBJ} ${PS_cgame_NATIVE_OBJ} ${PS_ui_NATIVE_OBJ})
