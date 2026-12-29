// mrcc - A C Compiler system on MapReduce
// Zhiqiang Ma, https://www.ericzma.com

#include <stdarg.h>

#include <stdio.h>
#include <stdlib.h>

#include <string.h>
#include <time.h>
#include <ctype.h>
#include <assert.h>
#include <fcntl.h>

#include <sys/fcntl.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <unistd.h>

#include <signal.h>

#include <sys/resource.h>
#include <sys/wait.h>
#include <sys/poll.h>

#include "utils.h"
#include "stringutils.h"
#include "args.h"
#include "netfsutils.h"
#include "exec.h"
#include "trace.h"


// MapReduce operation command
const char* mr_exec_cmd_streaming_jar = "/lhome/mr/hadoop-0.20.2/contrib/streaming/hadoop-0.20.2-streaming.jar";
const char* mr_exec_cmd_mapper = "/usr/bin/mrcc-map";

/*
 * argv is the compiler command line: argv[0] the compiler, then its options,
 * with the output name already replaced by call_mapper(). It is handed to the
 * mapper as
 *
 *     mrcc-map CPP_FILE OUTPUT_FILE COMPILER [COMPILER_OPTIONS]
 *
 * and MapReduce controls the running of the job.
 */
int mr_exec(char** argv, char* cpp_fname, char* out_fname)
{
    int ret;
    char* out_dir = NULL;
    char* fs_out_dir = NULL;
    char** mapper_argv = NULL;
    char* mapper_argv_str = NULL;
    /* hadoop jar <streaming jar> -mapper <cmd> -numReduceTasks 0
     *   -input null -output <dir>
     * is 11 words; the array must hold them plus the NULL terminator. */
    char* hadoop_argv[16];
    int argc;

    if ((out_dir = name_local_cpp_to_local_outdir(cpp_fname)) == NULL) {
        return EXIT_OUT_OF_MEMORY;
    }
    fs_out_dir = name_local_to_fs(out_dir);
    free(out_dir);
    if (fs_out_dir == NULL) {
        return EXIT_OUT_OF_MEMORY;
    }

    /* Hadoop streaming hands the -mapper string to a shell on the mapper
     * node, so every word of the mapper command is quoted for that shell. */
    argc = argv_len(argv);
    mapper_argv = malloc((argc + 4) * sizeof(char *));
    if (mapper_argv == NULL) {
        free(fs_out_dir);
        return EXIT_OUT_OF_MEMORY;
    }
    mapper_argv[0] = (char *) mr_exec_cmd_mapper;
    mapper_argv[1] = cpp_fname;
    mapper_argv[2] = out_fname;
    memcpy(mapper_argv + 3, argv, (argc + 1) * sizeof(char *));
    mapper_argv_str = argv_to_shell_str(mapper_argv);
    free(mapper_argv);
    if (mapper_argv_str == NULL) {
        free(fs_out_dir);
        return EXIT_OUT_OF_MEMORY;
    }

    /* Run hadoop itself without a shell: the file names must reach it
     * verbatim and must not be interpreted. */
    argc = 0;
    hadoop_argv[argc++] = (char *) hadoop_cmd;
    hadoop_argv[argc++] = "jar";
    hadoop_argv[argc++] = (char *) mr_exec_cmd_streaming_jar;
    hadoop_argv[argc++] = "-mapper";
    hadoop_argv[argc++] = mapper_argv_str;
    hadoop_argv[argc++] = "-numReduceTasks";
    hadoop_argv[argc++] = "0";
    hadoop_argv[argc++] = "-input";
    hadoop_argv[argc++] = "null";
    hadoop_argv[argc++] = "-output";
    hadoop_argv[argc++] = fs_out_dir;
    hadoop_argv[argc] = NULL;

    rs_log_info("mr_exec: %s", mapper_argv_str);
    trace_argv("mr_exec", hadoop_argv);

    ret = run_command(hadoop_argv);
    /* Keep hadoop's exit status if the job failed; only a clean run reports
     * a failure to register the output directory for cleanup. */
    if (ret == 0)
        ret = add_cleanup_fs(fs_out_dir);

    free(mapper_argv_str);
    free(fs_out_dir);

    return ret;
}

