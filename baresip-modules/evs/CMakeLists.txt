# baresip app module "evs" (KSipPhone, optional): built by cmake/BundledBaresip.cmake with
# -DAPP_MODULES_DIR=<ksipphone>/baresip-modules -DAPP_MODULES=evs -DEVS_RI_DIR=<prefix of lib3gpp-evs>
project(evs)

find_path(EVS_RI_INCLUDE_DIR prot.h PATHS ${EVS_RI_DIR}/include NO_DEFAULT_PATH)
find_library(EVS_RI_LIBRARY NAMES 3gpp-evs PATHS ${EVS_RI_DIR}/lib NO_DEFAULT_PATH)
if(NOT EVS_RI_INCLUDE_DIR OR NOT EVS_RI_LIBRARY)
  message(FATAL_ERROR "evs: 3GPP EVS reference implementation not found in '${EVS_RI_DIR}'")
endif()
if(NOT CMAKE_OBJCOPY)
  message(FATAL_ERROR "evs: objcopy is needed")
endif()

# The RI contains its own AMR-WB code and basic operators (shr, sub, wb_vad, ISF tables, ...) with the
# same global names as OpenCORE / VisualOn: link the wrapper with the RI objects it needs into one
# relocatable object and keep only the evs_ri_* functions global, so nothing clashes in a static baresip.
add_library(evs_ri_wrap OBJECT evs_ri.c)
set_target_properties(evs_ri_wrap PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(evs_ri_wrap PRIVATE ${EVS_RI_INCLUDE_DIR})
set(_local_o ${CMAKE_CURRENT_BINARY_DIR}/evs_ri_local.o)
set(_local_a ${CMAKE_CURRENT_BINARY_DIR}/libevs_ri_local.a)
add_custom_command(OUTPUT ${_local_a}
  COMMAND ${CMAKE_LINKER} -r -o ${_local_o} $<TARGET_OBJECTS:evs_ri_wrap> ${EVS_RI_LIBRARY}
  COMMAND ${CMAKE_OBJCOPY} --keep-global-symbols=${CMAKE_CURRENT_SOURCE_DIR}/evs_ri.syms ${_local_o}
  COMMAND ${CMAKE_COMMAND} -E rm -f ${_local_a}
  COMMAND ${CMAKE_AR} rcs ${_local_a} ${_local_o}
  DEPENDS evs_ri_wrap $<TARGET_OBJECTS:evs_ri_wrap> ${EVS_RI_LIBRARY} ${CMAKE_CURRENT_SOURCE_DIR}/evs_ri.syms
  COMMAND_EXPAND_LISTS
  COMMENT "evs: isolating the symbols of the EVS reference implementation")
add_custom_target(evs_ri_local DEPENDS ${_local_a})

if(STATIC)
  add_library(${PROJECT_NAME} OBJECT evs.c)
else()
  add_library(${PROJECT_NAME} MODULE evs.c)
endif()
add_dependencies(${PROJECT_NAME} evs_ri_local)
target_link_libraries(${PROJECT_NAME} PRIVATE ${_local_a} m)
