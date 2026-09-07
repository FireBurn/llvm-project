add_libc_testsuite(libc-netdb-integration-tests PARENT libc-integration-tests)

add_integration_test(
  ask_server_test
  SUITE
    libc-netdb-integration-tests
  SRCS
    ask_server_test.cpp
  DEPENDS
    libc.hdr.sys_socket_macros
    libc.hdr.types.size_t
    libc.hdr.types.socklen_t
    libc.hdr.types.ssize_t
    libc.hdr.types.struct_sockaddr_in
    libc.include.pthread
    libc.src.netdb.resolv.ask_server
    libc.src.pthread.pthread_create
    libc.src.pthread.pthread_join
    libc.src.sys.socket.bind
    libc.src.sys.socket.getsockname
    libc.src.sys.socket.recvfrom
    libc.src.sys.socket.sendto
    libc.src.sys.socket.socket
    libc.src.unistd.close
)
