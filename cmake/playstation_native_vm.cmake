function(ps_add_native_module PLATFORM_DIR TOOLCHAIN_BIN MOD DEFINE INCDIR)
  if(NOT DEFINED PS_NATIVE_LD)
    set(PS_NATIVE_LD "${TOOLCHAIN_BIN}/prospero-lld")
  endif()
  if(NOT DEFINED PS_NATIVE_OBJCOPY)
    set(PS_NATIVE_OBJCOPY "${TOOLCHAIN_BIN}/llvm-objcopy")
  endif()
  set(MOD_SRCS ${ARGN})
  add_library(wop_${MOD}_objs OBJECT ${MOD_SRCS})
  target_compile_definitions(wop_${MOD}_objs PRIVATE ${DEFINE})
  target_compile_options(wop_${MOD}_objs PRIVATE -fvisibility=hidden)
  target_include_directories(wop_${MOD}_objs PRIVATE ${INCDIR} ${CODE_DIR}/game ${CODE_DIR}/qcommon ${PLATFORM_DIR} ${CODE_DIR}/sys)
  set(OUT_OBJ "${CMAKE_CURRENT_BINARY_DIR}/${MOD}_native.o")
  set(PART_OBJ "${CMAKE_CURRENT_BINARY_DIR}/native_tmp/${MOD}_partial.o")
  set(REN_OBJ "${CMAKE_CURRENT_BINARY_DIR}/native_tmp/${MOD}_renamed.o")
  set(LD_SCRIPT "${CODE_DIR}/playstation/${MOD}.ld")
  add_custom_command(
    OUTPUT ${OUT_OBJ}
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/native_tmp"
    COMMAND "${PS_NATIVE_LD}" -r -T "${LD_SCRIPT}" $<TARGET_OBJECTS:wop_${MOD}_objs> -o "${PART_OBJ}"
    COMMAND "${PS_NATIVE_OBJCOPY}" --redefine-sym dllEntry=${MOD}_dllEntry --redefine-sym vmMain=${MOD}_vmMain "${PART_OBJ}" "${REN_OBJ}"
    COMMAND "${PS_NATIVE_OBJCOPY}" -G ${MOD}_dllEntry -G ${MOD}_vmMain -G __${MOD}_data_start -G __${MOD}_data_end -G __${MOD}_bss_start -G __${MOD}_bss_end "${REN_OBJ}" "${OUT_OBJ}"
    DEPENDS wop_${MOD}_objs $<TARGET_OBJECTS:wop_${MOD}_objs> ${MOD_SRCS} "${LD_SCRIPT}"
    COMMAND_EXPAND_LISTS
    COMMENT "Building native PlayStation ${MOD} module"
  )
  set(PS_${MOD}_NATIVE_OBJ "${OUT_OBJ}" PARENT_SCOPE)
endfunction()
