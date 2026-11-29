# Build the 3GPP EVS reference implementation (TS 26.443, floating point) as a static library.
# cmake -DZIP=<26443-xxx.zip> -DWORK=<dir> -DPREFIX=<install prefix> -P BuildEvsRI.cmake
# The RI is not open-source licensed and EVS is covered by patents: the user supplies the package
# (https://www.3gpp.org/ftp/Specs/archive/26_series/26.443/), nothing is downloaded here.
if(NOT EXISTS "${ZIP}")
  message(FATAL_ERROR "EVS reference implementation package not found: '${ZIP}'")
endif()
file(REMOVE_RECURSE "${WORK}/ri")
file(MAKE_DIRECTORY "${WORK}/ri")
execute_process(COMMAND ${CMAKE_COMMAND} -E tar xf "${ZIP}" WORKING_DIRECTORY "${WORK}/ri" COMMAND_ERROR_IS_FATAL ANY)
file(GLOB _inner "${WORK}/ri/*ANSI-C_source_code.zip")
if(_inner)
  list(GET _inner 0 _inner)
  execute_process(COMMAND ${CMAKE_COMMAND} -E tar xf "${_inner}" WORKING_DIRECTORY "${WORK}/ri" COMMAND_ERROR_IS_FATAL ANY)
endif()
set(_src "${WORK}/ri/c-code")
if(NOT EXISTS "${_src}/Makefile")
  message(FATAL_ERROR "no c-code/Makefile in '${ZIP}' (expected the TS 26.443 floating-point package)")
endif()
cmake_host_system_information(RESULT _n QUERY NUMBER_OF_LOGICAL_CORES)
execute_process(COMMAND ${CMAKE_COMMAND} -E env DEBUG=0 RELEASE=1 "CFLAGS=-DNDEBUG -fPIC -O2 -w"
                        make -j${_n} WORKING_DIRECTORY "${_src}" COMMAND_ERROR_IS_FATAL ANY)
# the RI main programs define the debug counter 'frame'; the library needs it without them
file(WRITE "${_src}/build/frame_counter.c" "long frame = 0;\n")
execute_process(COMMAND cc -O2 -fPIC -c frame_counter.c -o frame_counter.o WORKING_DIRECTORY "${_src}/build"
                COMMAND_ERROR_IS_FATAL ANY)
file(GLOB _objs "${_src}/build/*.o")
list(FILTER _objs EXCLUDE REGEX "/(decoder|encoder)\\.o$")
file(MAKE_DIRECTORY "${PREFIX}/lib" "${PREFIX}/include")
file(REMOVE "${PREFIX}/lib/lib3gpp-evs.a")
execute_process(COMMAND ar rcs "${PREFIX}/lib/lib3gpp-evs.a" ${_objs} COMMAND_ERROR_IS_FATAL ANY)
file(GLOB _hdrs "${_src}/lib_com/*.h" "${_src}/lib_dec/*.h" "${_src}/lib_enc/*.h")
file(COPY ${_hdrs} DESTINATION "${PREFIX}/include")
message(STATUS "EVS reference implementation: ${PREFIX}/lib/lib3gpp-evs.a")
