# Applies one patch to a fetched source tree (run by FetchContent's PATCH_COMMAND from inside that tree).
# Skips it if it is already applied, so re-running configure is safe; fails loudly if it fits neither way.
#   cmake -DPATCH=<file> -P apply.cmake
find_package(Git REQUIRED)
execute_process(COMMAND "${GIT_EXECUTABLE}" apply --reverse --check --ignore-whitespace "${PATCH}" RESULT_VARIABLE applied OUTPUT_QUIET ERROR_QUIET)
if(applied EQUAL 0)
	message(STATUS "Patch already applied: ${PATCH}")
	return()
endif()
execute_process(COMMAND "${GIT_EXECUTABLE}" apply --ignore-whitespace "${PATCH}" RESULT_VARIABLE result)
if(NOT result EQUAL 0)
	message(FATAL_ERROR "Could not apply ${PATCH}")
endif()
message(STATUS "Applied patch: ${PATCH}")
