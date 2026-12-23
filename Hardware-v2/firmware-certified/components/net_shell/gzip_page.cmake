# Packs a page with gzip -9n: no name and no time go into the result, so the
# same page always gives the same bytes.
# Run with: cmake -DPAGE=<page> -DPACKED=<page.gz> -P gzip_page.cmake
find_program(GZIP gzip REQUIRED)
execute_process(COMMAND "${GZIP}" -9nc "${PAGE}"
  OUTPUT_FILE "${PACKED}" COMMAND_ERROR_IS_FATAL ANY)
