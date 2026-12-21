# FetchRules.cmake: brings the pinned uses-rules into <project>/.uses-rules.
#
# The commit (or tag) to use is the only content of RULES_REF. A floating
# branch is never accepted. If .uses-rules is missing or sits on another
# commit, it is fetched again; if that fails the configuration stops with
# an explicit error, so a build can never run with unknown rules.
#
# To change the rules: edit RULES_REF, run `uses-certifier certify .
# --certificate --min-level gold`, `uses-certifier stamp .` and commit all
# three together.

cmake_minimum_required(VERSION 3.22)

include_guard(GLOBAL)

function(uses_rules_fetch project_dir)
  file(STRINGS "${project_dir}/RULES_REF" ref LIMIT_COUNT 1)
  if(NOT ref MATCHES "^[0-9a-f]+$|^v[0-9][0-9A-Za-z._-]*$")
    message(FATAL_ERROR
      "RULES_REF must hold a commit SHA or a version tag of uses-rules, "
      "not '${ref}' (a floating branch is not accepted).")
  endif()
  find_program(USES_CERTIFIER uses-certifier REQUIRED)
  _uses_certifier_require("${project_dir}" ${USES_CERTIFIER})
  set(rules "${project_dir}/.uses-rules")
  _uses_rules_current(${rules} current)
  if(NOT current MATCHES "^${ref}")
    _uses_rules_download(${rules} ${ref})
  endif()
  set(ENV{USES_RULES_PATH} "${rules}")
endfunction()

# Commit checked out in the rules folder, or empty.
function(_uses_rules_current rules out)
  execute_process(COMMAND git -C "${rules}" rev-parse HEAD
    OUTPUT_VARIABLE head ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
  set(${out} "${head}" PARENT_SCOPE)
endfunction()

function(_uses_rules_download rules ref)
  execute_process(
    COMMAND ${CMAKE_COMMAND} -E env USES_RULES_CACHE=${rules}
            ${USES_CERTIFIER} fetch-rules --ref ${ref}
    RESULT_VARIABLE status ERROR_VARIABLE detail)
  if(NOT status EQUAL 0)
    message(FATAL_ERROR
      "Cannot fetch uses-rules ${ref} into ${rules}: ${detail}\n"
      "The build needs the pinned rules and a network the first time.")
  endif()
endfunction()

# Stops when the installed uses-certifier is older than USES_CERTIFIER_MIN
# (C++ analysis and fetch-rules by commit arrive with that version).
function(_uses_certifier_require project_dir tool)
  file(STRINGS "${project_dir}/USES_CERTIFIER_MIN" minimum LIMIT_COUNT 1)
  execute_process(COMMAND ${tool} --version
    OUTPUT_VARIABLE installed OUTPUT_STRIP_TRAILING_WHITESPACE)
  string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" installed "${installed}")
  if(installed STREQUAL "" OR installed VERSION_LESS minimum)
    message(FATAL_ERROR
      "uses-certifier ${minimum} or newer is required, found "
      "'${installed}'. Install it: pip install --upgrade "
      "git+https://github.com/manvalan/uses-certifier")
  endif()
endfunction()
