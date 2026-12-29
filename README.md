# mrcc - A Distributed C Compiler System on MapReduce #

*Notes: this tool was written in around year 2009 to 2010. It may need significant modifications to work with latest Hadoop and gcc compilers. /Eric*

## Introduction ##

mrcc is an open source compilation system that uses MapReduce to distribute C code compilation across
the servers in the cloud computing platform. mrcc is originally built to use Hadoop, but it is easy to
transform it to other cloud computing platform by only changing the interface to the computing platform.

Introduction to the architecture, implementation and installation instruction of mrcc can be found in
the [mrcc document](https://www.systutorials.com/mrcc-a-distributed-c-compiler-system-on-mapreduce/).

## Build ##

mrcc needs only a C compiler and a POSIX C library. Either build system produces the `mrcc` client and
the `mrcc-map` mapper:

    cmake -S . -B build && cmake --build build
    make

With CMake, run `ctest` in `build/` for the smoke tests and `cmake --install build` to install both
programs into `CMAKE_INSTALL_PREFIX/bin` (default: `/usr/local/bin`). `make install` copies them into
`/usr/bin`.

The Hadoop client, the streaming jar and the mapper location are hardcoded in `src/netfsutils.c` and
`src/mrutils.c`; adjust them to your cluster before installing.

## License ##

GPL

## Authors ##

- [Eric Z. Ma](https://www.ericzma.com/)
- distcc authors (the code base includes distcc codes. Kudos to distcc developers!)
