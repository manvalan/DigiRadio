# Fails unless the build packs a page into the same bytes twice, whatever the
# name and the time of the file it packs.
# Run with: cmake -DPACK=<gzip_page.cmake> -DPAGE=<page> -DWORK=<dir> -P ...
file(REMOVE_RECURSE "${WORK}")
foreach(copy first second)
  file(MAKE_DIRECTORY "${WORK}/${copy}")
  configure_file("${PAGE}" "${WORK}/${copy}/${copy}.html" COPYONLY)
  file(TOUCH "${WORK}/${copy}/${copy}.html")
  execute_process(COMMAND "${CMAKE_COMMAND}"
    "-DPAGE=${WORK}/${copy}/${copy}.html"
    "-DPACKED=${WORK}/${copy}.gz" -P "${PACK}"
    COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1)
endforeach()
execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files
  "${WORK}/first.gz" "${WORK}/second.gz" RESULT_VARIABLE differ)
if(differ)
  message(FATAL_ERROR "the packed page is not reproducible")
endif()
file(SIZE "${WORK}/first.gz" packed)
if(packed EQUAL 0)
  message(FATAL_ERROR "the packed page is empty")
endif()
