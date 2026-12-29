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

# A compile that fails must fail mrcc too, with the compiler's own exit
# status, so that a build system driving mrcc can see it.
file(WRITE "${work_dir}/broken.c"
    "int mrcc_test(void)\n{\n    return undefined_name;\n}\n")
file(REMOVE "${work_dir}/broken.o")

execute_process(
    COMMAND "${MRCC_BIN}" "${MRCC_CC}" -c broken.c -o broken.o
    WORKING_DIRECTORY "${work_dir}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE stdout
    ERROR_VARIABLE stderr)

if(result EQUAL 0)
    message(FATAL_ERROR
        "mrcc exited with 0 although the compiler failed:\n${stdout}${stderr}")
endif()
if(NOT result EQUAL 1)
    message(FATAL_ERROR
        "mrcc exited with ${result}, expected the compiler's exit status 1:\n${stderr}")
endif()
if(EXISTS "${work_dir}/broken.o")
    message(FATAL_ERROR "mrcc left a broken.o behind from a failed compile")
endif()
