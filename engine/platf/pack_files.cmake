# Packs files into a source file, as a zip.
#   cmake -DFROM=<folder> -DFILES=<paths in it, with | between> -DOUT=<.cpp> -P pack_files.cmake
# A file from somewhere else: "<path to have in the folder>=<its own path>".
string(REPLACE "|" ";" FILES "${FILES}")
set(ZIP "${OUT}.zip")
set(STAGE "${OUT}.files")
file(REMOVE_RECURSE "${STAGE}")
set(NAMES)
foreach(FILE ${FILES})
  if(FILE MATCHES "^(.*)=(.*)$")
    set(NAME "${CMAKE_MATCH_1}")
    set(PATH_FROM "${CMAKE_MATCH_2}")
  else()
    set(NAME "${FILE}")
    set(PATH_FROM "${FROM}/${FILE}")
  endif()
  configure_file("${PATH_FROM}" "${STAGE}/${NAME}" COPYONLY)
  list(APPEND NAMES "${NAME}")
endforeach()
execute_process(
  COMMAND ${CMAKE_COMMAND} -E tar cf "${ZIP}" --format=zip "--mtime=2000-01-01 00:00:00" -- ${NAMES}
  WORKING_DIRECTORY "${STAGE}"
  RESULT_VARIABLE FAILED)
if(FAILED)
  message(FATAL_ERROR "The engine's files could not be packed.")
endif()
file(READ "${ZIP}" BYTES HEX)
string(LENGTH "${BYTES}" SIZE)
math(EXPR SIZE "${SIZE} / 2")
string(REGEX REPLACE "(................................)" "\\1\n" BYTES "${BYTES}")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," BYTES "${BYTES}")
file(WRITE "${OUT}" "// made by engine/platf/pack_files.cmake
extern const unsigned int engine_packed_files_size;
extern const unsigned char engine_packed_files[];
const unsigned int engine_packed_files_size = ${SIZE};
const unsigned char engine_packed_files[] = {
${BYTES}
};
")
