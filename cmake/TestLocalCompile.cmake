# Smoke test: compile one file through mrcc without a MapReduce cluster.
# mrcc cannot distribute the job and must fall back to a local compile.
set(work_dir "${MRCC_WORK_DIR}")
file(REMOVE_RECURSE "${work_dir}")
file(MAKE_DIRECTORY "${work_dir}")
file(WRITE "${work_dir}/hello.c" "int mrcc_test(void)\n{\n    return 42;\n}\n")

execute_process(
    COMMAND "${MRCC_BIN}" "${MRCC_CC}" -c hello.c -o hello.o
    WORKING_DIRECTORY "${work_dir}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE stdout
    ERROR_VARIABLE stderr)

if(NOT result EQUAL 0)
    message(FATAL_ERROR "mrcc exited with ${result}:\n${stderr}")
endif()
if(NOT EXISTS "${work_dir}/hello.o")
    message(FATAL_ERROR "mrcc exited with 0 but produced no hello.o:\n${stderr}")
endif()
