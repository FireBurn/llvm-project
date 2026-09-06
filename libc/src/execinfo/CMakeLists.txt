add_header_library(
  unwind
  HDRS
    unwind.h
  DEPENDS
    libc.hdr.stdint_proxy
    libc.src.__support.macros.config
)

add_header_library(
  backtrace_line
  HDRS
    backtrace_line.h
  DEPENDS
    libc.hdr.stdint_proxy
    libc.hdr.types.dl_info
    libc.hdr.types.size_t
    libc.src.__support.macros.attributes
    libc.src.__support.macros.config
    libc.src.dlfcn.dladdr
)

add_entrypoint_object(
  backtrace
  SRCS
    backtrace.cpp
  HDRS
    backtrace.h
  COMPILE_OPTIONS
    ${libc_opt_high_flag}
    # The unwinder walks the stack from the frame this call is in, so this one
    # translation unit needs the tables to describe it. The rest of the
    # library is built without them.
    -fasynchronous-unwind-tables
  DEPENDS
    .unwind
    libc.hdr.dlfcn_macros
    libc.src.__support.common
    libc.src.__support.elf.passive_abi
    libc.src.__support.macros.config
    libc.src.__support.threads.callonce
    libc.src.dlfcn.dlopen
    libc.src.dlfcn.dlsym
)

add_entrypoint_object(
  backtrace_symbols_fd
  SRCS
    backtrace_symbols_fd.cpp
  HDRS
    backtrace_symbols_fd.h
  DEPENDS
    .backtrace_line
    libc.hdr.errno_macros
    libc.hdr.types.size_t
    libc.hdr.types.ssize_t
    libc.src.__support.OSUtil.linux.syscall_wrappers.write
    libc.src.__support.common
    libc.src.__support.macros.config
    libc.src.dlfcn.dladdr
)

add_entrypoint_object(
  backtrace_symbols
  SRCS
    backtrace_symbols.cpp
  HDRS
    backtrace_symbols.h
  DEPENDS
    .backtrace_line
    libc.hdr.func.malloc
    libc.hdr.types.size_t
    libc.src.__support.common
    libc.src.__support.macros.config
    libc.src.dlfcn.dladdr
)
