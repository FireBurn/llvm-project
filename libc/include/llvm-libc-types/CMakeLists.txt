# Helper function to set up dependencies if they exist.
function(add_type_header name)
  cmake_parse_arguments(
    "TYPE_HEADER"
    "" # Optional arguments
    "HDR;DEST_HDR" # Single value arguments
    "DEPENDS" # Multi-value arguments
    ${ARGN}
  )
  if(TYPE_HEADER_DEST_HDR)
    set(dest_header_arg DEST_HDR ${TYPE_HEADER_DEST_HDR})
  endif()
  set(deps)
  if(TARGET libc.include.llvm-libc-types.${LIBC_TARGET_OS}.${name})
    list(APPEND deps .${LIBC_TARGET_OS}.${name})
  endif()
  if(TARGET libc.include.llvm-libc-types.${LIBC_TARGET_ARCHITECTURE}.${name})
    list(APPEND deps .${LIBC_TARGET_ARCHITECTURE}.${name})
  endif()
  if(TYPE_HEADER_DEPENDS)
    list(APPEND deps ${TYPE_HEADER_DEPENDS})
  endif()
  add_header(
    ${name}
    HDR
      ${TYPE_HEADER_HDR}
    ${dest_header_arg}
    DEPENDS
      ${deps}
  )
endfunction()

add_header(sa_family_t HDR sa_family_t.h)
add_header(struct_sockaddr HDR struct_sockaddr.h DEPENDS .sa_family_t)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${LIBC_TARGET_OS})
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/${LIBC_TARGET_OS})
endif()

add_header(off_t HDR off_t.h)
add_header(off64_t HDR off64_t.h)
add_header(size_t HDR size_t.h)
add_header(
  rsize_t
  HDR
    rsize_t.h
  DEPENDS
    .size_t
    libc.include.llvm-libc-macros.annex_k_macros
)
add_header(reclen_t HDR reclen_t.h)
add_header(ssize_t HDR ssize_t.h)
add_header(intptr_t HDR intptr_t.h)
add_header(__atfork_callback_t HDR __atfork_callback_t.h)
add_header(__search_compare_t HDR __search_compare_t.h)
add_header(__call_once_func_t HDR __call_once_func_t.h)
add_header(__dl_iterate_phdr_callback_t HDR __dl_iterate_phdr_callback_t.h DEPENDS .size_t)
add_header(__exec_argv_t HDR __exec_argv_t.h)
add_header(__exec_envp_t HDR __exec_envp_t.h)
add_header(__futex_word HDR __futex_word.h)
add_header(pid_t HDR pid_t.h)
add_header(__mutex_type HDR __mutex_type.h DEPENDS .__futex_word .pid_t .size_t)
add_header(__barrier_type HDR __barrier_type.h)
add_header(__pthread_once_func_t HDR __pthread_once_func_t.h)
add_header(__pthread_start_t HDR __pthread_start_t.h)
add_header(__pthread_tss_dtor_t HDR __pthread_tss_dtor_t.h)
add_header(struct___pthread_cleanup_frame HDR struct___pthread_cleanup_frame.h)
add_header(__qsortcompare_t HDR __qsortcompare_t.h)
add_header(__qsortrcompare_t HDR __qsortrcompare_t.h)
add_header(__thread_type HDR __thread_type.h)
add_header(blkcnt_t HDR blkcnt_t.h)
add_header(blksize_t HDR blksize_t.h)
add_header(cc_t HDR cc_t.h)
add_header(clock_t HDR clock_t.h)
add_header(clockid_t HDR clockid_t.h)
add_header(cnd_t HDR cnd_t.h DEPENDS .__futex_word)
add_header(cookie_io_functions_t HDR cookie_io_functions_t.h DEPENDS .off_t .ssize_t)
add_header(cpu_set_t HDR cpu_set_t.h)
add_header(double_t HDR double_t.h)
add_header(DIR HDR DIR.h)
add_header(caddr_t HDR caddr_t.h)
add_header(dev_t HDR dev_t.h)
add_header(div_t HDR div_t.h)
add_header(eventfd_t HDR eventfd_t.h)
add_header(id_t HDR id_t.h)
add_header(idtype_t HDR idtype_t.h)
add_header(ino64_t HDR ino64_t.h)
add_header(blkcnt64_t HDR blkcnt64_t.h)
add_header(fsblkcnt64_t HDR fsblkcnt64_t.h)
add_header(fsfilcnt64_t HDR fsfilcnt64_t.h)
add_header(rlim64_t HDR rlim64_t.h)
add_header(u_int HDR u_int.h)
add_header(u_int16_t HDR u_int16_t.h)
add_header(u_int8_t HDR u_int8_t.h)
add_header(u_long HDR u_long.h)
add_header(u_short HDR u_short.h)
add_header(ulong HDR ulong.h)
add_header(ushort HDR ushort.h)
add_header(useconds_t HDR useconds_t.h)
add_header(__off_t HDR __off_t.h)
add_header(__off64_t HDR __off64_t.h)
add_header(__uint64_t HDR __uint64_t.h)

add_header(errno_t HDR errno_t.h DEPENDS libc.include.llvm-libc-macros.annex_k_macros)
add_header(
  constraint_handler_t
  HDR
    constraint_handler_t.h
  DEPENDS
    .errno_t
    libc.include.llvm-libc-macros.annex_k_macros
)
add_header(ldiv_t HDR ldiv_t.h)
add_header(lldiv_t HDR lldiv_t.h)
add_type_header(
  loff_t
  HDR
    loff_t.h
)
add_header(FILE HDR FILE.h)
add_header(fd_mask HDR fd_mask.h DEPENDS libc.include.llvm-libc-macros.sys_select_macros)
add_header(fd_set HDR fd_set.h DEPENDS libc.include.llvm-libc-macros.sys_select_macros)
add_header(fenv_t HDR fenv_t.h)
add_header(enum_android_fdsan_error_level HDR enum_android_fdsan_error_level.h)
add_header(enum_android_fdsan_owner_type HDR enum_android_fdsan_owner_type.h)
add_header(struct_android_namespace_t HDR struct_android_namespace_t.h)
add_header(crash_detail_t HDR crash_detail_t.h)
add_header(android_dlextinfo HDR android_dlextinfo.h DEPENDS .off64_t .size_t .struct_android_namespace_t)
add_header(enum_nss_status HDR enum_nss_status.h)
add_header(fexcept_t HDR fexcept_t.h)
add_header(float_t HDR float_t.h)
add_header(gid_t HDR gid_t.h)
add_header(uid_t HDR uid_t.h)
add_header(imaxdiv_t HDR imaxdiv_t.h)
add_header(in_addr_t HDR in_addr_t.h)
add_header(in_port_t HDR in_port_t.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_option HDR struct_option.h)
add_header(struct_in_addr HDR struct_in_addr.h DEPENDS .in_addr_t libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_in6_addr HDR struct_in6_addr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_in6_pktinfo HDR struct_in6_pktinfo.h DEPENDS .struct_in6_addr)
add_header(struct_in6_rtmsg HDR struct_in6_rtmsg.h DEPENDS .struct_in6_addr libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_ipv6_mreq HDR struct_ipv6_mreq.h DEPENDS .struct_in6_addr libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_ip_mreq HDR struct_ip_mreq.h DEPENDS .struct_in_addr libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_ip_mreq_source HDR struct_ip_mreq_source.h DEPENDS .struct_in_addr libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_ip_mreqn HDR struct_ip_mreqn.h DEPENDS .struct_in_addr libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_ip_msfilter HDR struct_ip_msfilter.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_in_addr libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_ip_opts HDR struct_ip_opts.h DEPENDS .struct_in_addr)
add_header(ino_t HDR ino_t.h)
add_header(key_t HDR key_t.h)
add_header(mbstate_t HDR mbstate_t.h)
add_header(mode_t HDR mode_t.h)
add_header(mtx_t HDR mtx_t.h DEPENDS .__futex_word .__mutex_type)
add_header(nfds_t HDR nfds_t.h)
add_header(nl_catd HDR nl_catd.h)
add_header(nl_item HDR nl_item.h)
add_header(nlink_t HDR nlink_t.h)
add_header(fpos_t HDR fpos_t.h DEPENDS .off_t .mbstate_t)
add_header(once_flag HDR once_flag.h DEPENDS .__futex_word)
add_header(posix_spawn_file_actions_t HDR posix_spawn_file_actions_t.h)
add_header(posix_tnode HDR posix_tnode.h)
add_header(struct_sched_param HDR struct_sched_param.h)
add_header(pthread_attr_t HDR pthread_attr_t.h DEPENDS .size_t .struct_sched_param)
add_header(pthread_cond_t HDR pthread_cond_t.h DEPENDS .__futex_word .size_t)
add_header(pthread_condattr_t HDR pthread_condattr_t.h DEPENDS .clockid_t)
add_header(pthread_key_t HDR pthread_key_t.h)
add_header(pthread_mutex_t HDR pthread_mutex_t.h DEPENDS .__futex_word .__mutex_type)
add_header(pthread_mutexattr_t HDR pthread_mutexattr_t.h)
add_header(pthread_barrier_t HDR pthread_barrier_t.h DEPENDS .__barrier_type)
add_header(pthread_barrierattr_t HDR pthread_barrierattr_t.h)
add_header(pthread_once_t HDR pthread_once_t.h)
add_header(pthread_rwlock_t HDR pthread_rwlock_t.h DEPENDS .__futex_word .pid_t)
add_header(pthread_rwlockattr_t HDR pthread_rwlockattr_t.h)
add_header(pthread_spinlock_t HDR pthread_spinlock_t.h DEPENDS .pid_t)
add_header(pthread_t HDR pthread_t.h DEPENDS .__thread_type)
add_header(pthread_id_np_t HDR pthread_id_np_t.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(rlim_t HDR rlim_t.h)
add_header(sem_t HDR sem_t.h DEPENDS .__futex_word)
add_header(shmatt_t HDR shmatt_t.h)
add_header(time_t HDR time_t_64.h DEST_HDR time_t.h)
add_header(timer_t HDR timer_t.h)
add_header(sig_t HDR sig_t.h)
add_header(sighandler_t HDR sighandler_t.h)
add_header(stack_t HDR stack_t.h DEPENDS .size_t)
add_header(suseconds_t HDR suseconds_t.h)
add_header(struct_dirent HDR struct_dirent.h DEPENDS .ino_t .off_t .reclen_t libc.include.llvm-libc-macros.limits_macros)
add_header(struct_hostent HDR struct_hostent.h)
add_header(HEADER HDR HEADER.h)
add_header(ns_sect HDR ns_sect.h)
add_header(ns_type HDR ns_type.h)
add_header(ns_class HDR ns_class.h)
add_header(ns_flag HDR ns_flag.h)
add_header(ns_msg HDR ns_msg.h DEPENDS .ns_sect libc.include.llvm-libc-macros.stdint_macros)
add_header(ns_rr HDR ns_rr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_netent HDR struct_netent.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_icmphdr HDR struct_icmphdr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_protoent HDR struct_protoent.h)
add_header(struct_servent HDR struct_servent.h)
add_header(struct_posix_dent HDR struct_posix_dent.h DEPENDS .ino_t .off_t .reclen_t)
add_header(struct_dl_phdr_info HDR struct_dl_phdr_info.h DEPENDS .size_t libc.include.llvm-libc-macros.link_macros)
add_header(
  struct_link_map
  HDR struct_link_map.h
  DEPENDS
    libc.include.llvm-libc-macros.link_macros
)
add_header(
  struct_r_debug
  HDR struct_r_debug.h
  DEPENDS
    .struct_link_map
    libc.include.llvm-libc-macros.link_macros
)
add_header(dl_info HDR Dl_info.h)
add_header(lmid_t HDR Lmid_t.h)
add_header(struct_f_owner_ex HDR struct_f_owner_ex.h DEPENDS .pid_t)
add_header(struct_flock HDR struct_flock.h DEPENDS .off_t .pid_t)
add_header(struct_flock64 HDR struct_flock64.h DEPENDS .off64_t .pid_t)
add_header(
  struct_ipc_perm
  HDR struct_ipc_perm.h
  DEPENDS
    .key_t
    .uid_t
    .gid_t
    .mode_t
)
add_header(struct_pollfd HDR struct_pollfd.h)
add_header(struct_rlimit HDR struct_rlimit.h DEPENDS .rlim_t)
add_header(struct_sembuf HDR struct_sembuf.h)
add_header(struct_seminfo HDR struct_seminfo.h)
add_header(
  struct_semid_ds
  HDR struct_semid_ds.h
  DEPENDS
    .struct_ipc_perm
    .time_t
)
add_header(
  struct_shmid_ds
  HDR struct_shmid_ds.h
  DEPENDS
    .pid_t
    .shmatt_t
    .size_t
    .struct_ipc_perm
    .time_t
)
add_header(struct_timeval HDR struct_timeval.h DEPENDS .suseconds_t .time_t)
add_header(struct_timezone HDR struct_timezone.h)
add_header(struct_itimerval HDR struct_itimerval.h DEPENDS .struct_timeval)
add_header(struct_rusage HDR struct_rusage.h DEPENDS .struct_timeval)
add_header(union_sigval HDR union_sigval.h)
add_header(siginfo_t HDR siginfo_t.h DEPENDS .union_sigval .pid_t .uid_t .clock_t)
add_header(sig_atomic_t HDR sig_atomic_t.h)
add_header(sigset_t HDR sigset_t.h DEPENDS libc.include.llvm-libc-macros.signal_macros)
add_header(sigset64_t HDR sigset64_t.h DEPENDS .sigset_t)
add_header(posix_spawnattr_t HDR posix_spawnattr_t.h DEPENDS .pid_t .sigset_t .struct_sched_param)
add_header(u_char HDR u_char.h)
add_header(u_int32_t HDR u_int32_t.h)
add_header(u_int64_t HDR u_int64_t.h)
add_header(quad_t HDR quad_t.h)
add_header(u_quad_t HDR u_quad_t.h)
add_header(uint HDR uint.h)
add_header(uint_t HDR uint_t.h)
add_header(__jmp_buf HDR __jmp_buf.h DEPENDS .sigset_t)
add_header(jmp_buf HDR jmp_buf.h DEPENDS .__jmp_buf)
add_header(sigjmp_buf HDR sigjmp_buf.h DEPENDS .__jmp_buf)
add_header(struct_sigaction HDR struct_sigaction.h DEPENDS .sigset_t .siginfo_t)
add_header(struct_sigaction64 HDR struct_sigaction64.h DEPENDS .sigset64_t .siginfo_t)
add_header(struct_sigevent HDR struct_sigevent.h DEPENDS .union_sigval .pthread_attr_t .pid_t)
add_header(struct_timespec HDR struct_timespec.h DEPENDS .time_t)
add_header(struct_utimbuf HDR struct_utimbuf.h DEPENDS .time_t)
add_header(struct_itimerspec HDR struct_itimerspec.h DEPENDS .struct_timespec)
add_header(
  struct_stat
  HDR struct_stat.h
  DEPENDS
    .dev_t .ino_t .mode_t .nlink_t .uid_t .gid_t .off_t .struct_timespec
    .blksize_t .blkcnt_t
)
add_header(struct_statx HDR struct_statx.h)
add_header(struct_tm HDR struct_tm.h)
add_header(struct_mtconfiginfo HDR struct_mtconfiginfo.h)
add_header(struct_tms HDR struct_tms.h DEPENDS .clock_t)
add_header(struct_timeb HDR struct_timeb.h DEPENDS .time_t)
add_header(struct_passwd HDR struct_passwd.h DEPENDS .uid_t .gid_t)
add_header(struct_group HDR struct_group.h DEPENDS .gid_t)
add_header(struct_sgrp HDR struct_sgrp.h)
add_header(struct_spwd HDR struct_spwd.h)
add_header(struct_mntent HDR struct_mntent.h)
add_header(iconv_t HDR iconv_t.h)
add_header(fpos64_t HDR fpos64_t.h DEPENDS .fpos_t)
add_header(wordexp_t HDR wordexp_t.h DEPENDS .size_t)
add_header(struct_FTW HDR struct_FTW.h)
add_header(prop_info HDR prop_info.h)
add_header(__prop_foreach_callback_t HDR __prop_foreach_callback_t.h DEPENDS .prop_info)
add_header(__prop_read_callback_t HDR __prop_read_callback_t.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(FTSENT HDR FTSENT.h DEPENDS .dev_t .ino_t .nlink_t .size_t .struct_stat)
add_header(__fts_compare_func_t HDR __fts_compare_func_t.h DEPENDS .FTSENT)
add_header(FTS HDR FTS.h DEPENDS .FTSENT .__fts_compare_func_t .dev_t .size_t)
add_header(__ftw_func_t HDR __ftw_func_t.h DEPENDS .struct_stat)
add_header(__nftw_func_t HDR __nftw_func_t.h DEPENDS .struct_FTW .struct_stat)
add_type_header(
  struct_sysinfo
  HDR
    struct_sysinfo.h
)
add_header(struct_utsname HDR struct_utsname.h)
add_header(thrd_start_t HDR thrd_start_t.h)
add_header(thrd_t HDR thrd_t.h DEPENDS .__thread_type)
add_header(tm_gmtoff_t HDR tm_gmtoff_t.h)
add_header(tss_t HDR tss_t.h)
add_header(tss_dtor_t HDR tss_dtor_t.h)
add_header(__atexithandler_t HDR __atexithandler_t.h)
add_header(__error_progname_t HDR __error_progname_t.h)
add_header(speed_t HDR speed_t.h)
add_header(tcflag_t HDR tcflag_t.h)
add_header(struct_termios HDR struct_termios.h DEPENDS .cc_t .speed_t .tcflag_t libc.include.llvm-libc-macros.termios_macros)
add_header(struct_winsize HDR struct_winsize.h)
add_header(__getoptargv_t HDR __getoptargv_t.h)
add_header(wchar_t HDR wchar_t.h)
add_header(char8_t HDR char8_t.h)
add_header(
  char16_t
  HDR
    char16_t.h
  DEPENDS
    libc.include.llvm-libc-macros.stdint_macros
)
add_header(
  char32_t
  HDR
    char32_t.h
  DEPENDS
    libc.include.llvm-libc-macros.stdint_macros
)
add_header(wint_t HDR wint_t.h)
add_header(wctype_t HDR wctype_t.h)
add_header(socklen_t HDR socklen_t.h)
add_header(struct_arpreq HDR struct_arpreq.h DEPENDS .struct_sockaddr)
add_header(struct_arpreq_old HDR struct_arpreq_old.h DEPENDS .struct_sockaddr)
add_header(struct_rtentry HDR struct_rtentry.h DEPENDS .struct_sockaddr)
add_header(struct_sockaddr_ll HDR struct_sockaddr_ll.h)
add_header(struct_packet_mreq HDR struct_packet_mreq.h)
add_header(struct_addrinfo HDR struct_addrinfo.h DEPENDS .socklen_t .struct_sockaddr)
add_header(struct_sockaddr_in HDR struct_sockaddr_in.h DEPENDS .in_port_t .sa_family_t .struct_in_addr libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(
  struct_sockaddr_in6
  HDR
    struct_sockaddr_in6.h
  DEPENDS
    .in_port_t
    .sa_family_t
    .struct_in6_addr
    libc.include.llvm-libc-macros.stdint_macros
)
add_header(struct_sockaddr_storage HDR struct_sockaddr_storage.h DEPENDS .sa_family_t)
add_header(
  struct_group_req
  HDR
    struct_group_req.h
  DEPENDS
    .struct_sockaddr_storage
    libc.include.llvm-libc-macros.stdint_macros
)
add_header(
  struct_group_source_req
  HDR
    struct_group_source_req.h
  DEPENDS
    .struct_sockaddr_storage
    libc.include.llvm-libc-macros.stdint_macros
)
add_header(struct_sockaddr_un HDR struct_sockaddr_un.h DEPENDS .sa_family_t)
add_type_header(
  struct_ifreq
  HDR
    struct_ifreq.h
)
add_header(tcp_seq HDR tcp_seq.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct___res_state HDR struct___res_state.h DEPENDS libc.include.llvm-libc-macros.resolv_macros libc.include.llvm-libc-macros.stdint_macros libc.include.llvm-libc-types.struct_in_addr libc.include.llvm-libc-types.struct_sockaddr_in libc.include.llvm-libc-types.struct_sockaddr_in6)
add_header(res_state HDR res_state.h DEPENDS libc.include.llvm-libc-types.struct___res_state)
add_header(n_short HDR n_short.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(n_long HDR n_long.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(n_time HDR n_time.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_tcp_info HDR struct_tcp_info.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_tcphdr HDR struct_tcphdr.h DEPENDS libc.include.llvm-libc-types.tcp_seq libc.include.llvm-libc-macros.endian_macros libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_ether_header HDR struct_ether_header.h DEPENDS libc.include.llvm-libc-macros.net_ethernet_macros libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_arphdr HDR struct_arphdr.h)
add_header(struct_mallinfo HDR struct_mallinfo.h DEPENDS .size_t)
add_header(struct_mallinfo2 HDR struct_mallinfo2.h DEPENDS .size_t)
add_header(struct_timex HDR struct_timex.h DEPENDS .struct_timeval)
add_header(struct_dqblk HDR struct_dqblk.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_utmp HDR struct_utmp.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .pid_t)
add_header(struct_lastlog HDR struct_lastlog.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_utmpx HDR struct_utmpx.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .pid_t)
add_header(mqd_t HDR mqd_t.h)
add_header(struct_mq_attr HDR struct_mq_attr.h)
add_header(struct_file_handle HDR struct_file_handle.h)
add_header(struct_statx HDR struct_statx.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_mount_attr HDR struct_mount_attr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_in_pktinfo HDR struct_in_pktinfo.h DEPENDS .struct_in_addr libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_in6_pktinfo HDR struct_in6_pktinfo.h DEPENDS .struct_in6_addr libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_ip6_mtuinfo HDR struct_ip6_mtuinfo.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_sockaddr_in6 libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_ether_arp HDR struct_ether_arp.h DEPENDS libc.include.llvm-libc-macros.net_ethernet_macros libc.include.llvm-libc-macros.stdint_macros .struct_arphdr)
add_header(struct_iphdr HDR struct_iphdr.h DEPENDS libc.include.llvm-libc-macros.endian_macros libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_ip HDR struct_ip.h DEPENDS libc.include.llvm-libc-macros.endian_macros libc.include.llvm-libc-macros.stdint_macros .struct_in_addr)
add_header(struct_igmp HDR struct_igmp.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_in_addr)
add_header(struct_icmp HDR struct_icmp.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_in_addr .struct_ip)
add_header(struct_ip6_hdr HDR struct_ip6_hdr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_in6_addr)
add_header(struct_ip6_hbh HDR struct_ip6_hbh.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_ip6_ext HDR struct_ip6_ext.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_ip6_dest HDR struct_ip6_dest.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_ip6_rthdr HDR struct_ip6_rthdr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_ip6_frag HDR struct_ip6_frag.h DEPENDS libc.include.llvm-libc-macros.stdint_macros libc.include.llvm-libc-macros.endian_macros)
add_header(struct_ip6_opt HDR struct_ip6_opt.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_ip6_rthdr0 HDR struct_ip6_rthdr0.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_in6_addr)
add_header(struct_icmp6_hdr HDR struct_icmp6_hdr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_in6_addr)
add_header(struct_ccs_modesel_head HDR struct_ccs_modesel_head.h)
add_header(struct_sg_iovec HDR struct_sg_iovec.h DEPENDS .size_t)
add_header(struct_sg_io_hdr HDR struct_sg_io_hdr.h)
add_header(struct_sg_scsi_id HDR struct_sg_scsi_id.h)
add_header(struct_sg_req_info HDR struct_sg_req_info.h)
add_header(struct_sg_header HDR struct_sg_header.h DEPENDS libc.include.llvm-libc-macros.scsi_sg_macros)
add_header(struct_ifconf HDR struct_ifconf.h DEPENDS .struct_ifreq libc.include.llvm-libc-macros.uapi_compat_macros)
add_header(struct_if_nameindex HDR struct_if_nameindex.h)
add_header(struct_ifaddrs HDR struct_ifaddrs.h DEPENDS .struct_sockaddr)
add_header(struct_iovec HDR struct_iovec.h DEPENDS .size_t)
add_header(struct_linger HDR struct_linger.h)
add_header(struct_ucred HDR struct_ucred.h DEPENDS .pid_t .uid_t .gid_t)
add_header(struct_cmsghdr HDR struct_cmsghdr.h DEPENDS .size_t)
add_header(struct_msghdr HDR struct_msghdr.h DEPENDS .size_t .socklen_t .struct_iovec)
add_header(struct_mmsghdr HDR struct_mmsghdr.h DEPENDS .struct_msghdr)
add_header(struct_iphdr HDR struct_iphdr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_type_header(
  struct_tcp_info
  HDR
    struct_tcp_info.h
)
add_header(struct_udphdr HDR struct_udphdr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_ether_addr HDR struct_ether_addr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(ns_class HDR ns_class.h)
add_header(ns_sect HDR ns_sect.h)
add_header(ns_type HDR ns_type.h)
add_header(ACTION HDR ACTION.h)
add_header(ENTRY HDR ENTRY.h)
add_header(VISIT HDR VISIT.h)
add_header(struct_hsearch_data HDR struct_hsearch_data.h)
add_header(glob_t HDR glob_t.h DEPENDS .size_t .struct_dirent .struct_stat)
add_header(regex_t HDR regex_t.h DEPENDS .size_t)
add_header(regoff_t HDR regoff_t.h)
add_header(regmatch_t HDR regmatch_t.h DEPENDS .regoff_t)
add_header(struct_epoll_event HDR struct_epoll_event.h)
add_header(struct_epoll_data HDR struct_epoll_data.h)
add_header(struct_inotify_event HDR struct_inotify_event.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(
  float128
  HDR
    float128.h
  DEPENDS
    libc.include.llvm-libc-macros.float_macros
)
add_header(
  cfloat128
  HDR
    cfloat128.h
  DEPENDS
    libc.include.llvm-libc-macros.cfloat128_macros
)
add_header(
  cfloat16
  HDR
    cfloat16.h
  DEPENDS
    libc.include.llvm-libc-macros.cfloat16_macros
)
add_header(fsblkcnt_t HDR fsblkcnt_t.h)
add_header(fsfilcnt_t HDR fsfilcnt_t.h)
add_header(
  struct_statvfs
  HDR
    struct_statvfs.h
  DEPENDS
    .fsblkcnt_t
    .fsfilcnt_t
)
add_header(fsid_t HDR fsid_t.h)
add_header(struct_fanotify_event_metadata HDR struct_fanotify_event_metadata.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_fanotify_event_info_header HDR struct_fanotify_event_info_header.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(struct_fanotify_event_info_fid HDR struct_fanotify_event_info_fid.h DEPENDS .fsid_t .struct_fanotify_event_info_header)
add_header(struct_fanotify_event_info_pidfd HDR struct_fanotify_event_info_pidfd.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_fanotify_event_info_header)
add_header(struct_fanotify_event_info_error HDR struct_fanotify_event_info_error.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_fanotify_event_info_header)
add_header(struct_fanotify_event_info_range HDR struct_fanotify_event_info_range.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_fanotify_event_info_header)
add_header(struct_fanotify_event_info_mnt HDR struct_fanotify_event_info_mnt.h DEPENDS libc.include.llvm-libc-macros.stdint_macros .struct_fanotify_event_info_header)
add_header(struct_fanotify_response HDR struct_fanotify_response.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(
  struct_statfs
  HDR
    struct_statfs.h
  DEPENDS
    .fsblkcnt_t
    .fsfilcnt_t
    .fsid_t
)
add_header(locale_t HDR locale_t.h)
add_header(struct_lconv HDR struct_lconv.h)
add_header(struct_mallinfo2 HDR struct_mallinfo2.h DEPENDS .size_t)
add_header(int_hk_t HDR int_hk_t.h)
add_header(int_hr_t HDR int_hr_t.h)
add_header(int_k_t HDR int_k_t.h)
add_header(int_lk_t HDR int_lk_t.h)
add_header(int_lr_t HDR int_lr_t.h)
add_header(int_r_t HDR int_r_t.h)
add_header(uint_uhk_t HDR uint_uhk_t.h)
add_header(uint_uhr_t HDR uint_uhr_t.h)
add_header(uint_uk_t HDR uint_uk_t.h)
add_header(uint_ulk_t HDR uint_ulk_t.h)
add_header(uint_ulr_t HDR uint_ulr_t.h)
add_header(uint_ur_t HDR uint_ur_t.h)

# ELF
add_header(Elf32_Addr HDR Elf32_Addr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf32_Half HDR Elf32_Half.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf32_Section HDR Elf32_Section.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf32_Lword HDR Elf32_Lword.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf32_Off HDR Elf32_Off.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf32_Sword HDR Elf32_Sword.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf32_Word HDR Elf32_Word.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf32_Relr HDR Elf32_Relr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf32_Xword HDR Elf32_Xword.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf32_auxv_t HDR Elf32_auxv_t.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(
  Elf32_Chdr
  HDR
    Elf32_Chdr.h
  DEPENDS
    .Elf32_Word
)
add_header(
  Elf32_Dyn
  HDR
    Elf32_Dyn.h
  DEPENDS
    .Elf32_Addr
    .Elf32_Sword
    .Elf32_Word
)
add_header(
  Elf32_Ehdr
  HDR
    Elf32_Ehdr.h
  DEPENDS
    .Elf32_Addr
    .Elf32_Half
    .Elf32_Off
    .Elf32_Word
)
add_header(Elf32_Nhdr HDR Elf32_Nhdr.h DEPENDS .Elf32_Word)
add_header(
  Elf32_Phdr
  HDR
    Elf32_Phdr.h
  DEPENDS
    .Elf32_Addr
    .Elf32_Off
    .Elf32_Word
)
add_header(
  Elf32_Rel
  HDR
    Elf32_Rel.h
  DEPENDS
    .Elf32_Addr
    .Elf32_Word
)
add_header(
  Elf32_Rela
  HDR
    Elf32_Rela.h
  DEPENDS
    .Elf32_Addr
    .Elf32_Sword
    .Elf32_Word
)
add_header(
  Elf32_Shdr
  HDR
    Elf32_Shdr.h
  DEPENDS
    .Elf32_Addr
    .Elf32_Off
    .Elf32_Word
)
add_header(
  Elf32_Sym
  HDR
    Elf32_Sym.h
  DEPENDS
    .Elf32_Addr
    .Elf32_Half
    .Elf32_Word
)
add_header(
  Elf32_Verdaux
  HDR
    Elf32_Verdaux.h
  DEPENDS
    .Elf32_Word
)
add_header(
  Elf32_Verdef
  HDR
    Elf32_Verdef.h
  DEPENDS
    .Elf32_Half
    .Elf32_Word
)
add_header(
  Elf32_Vernaux
  HDR
    Elf32_Vernaux.h
  DEPENDS
    .Elf32_Half
    .Elf32_Word
)
add_header(
  Elf32_Verneed
  HDR
    Elf32_Verneed.h
  DEPENDS
    .Elf32_Half
    .Elf32_Word
)
add_header(
  Elf32_Versym
  HDR
    Elf32_Versym.h
  DEPENDS
    .Elf32_Half
)

add_header(Elf64_Addr HDR Elf64_Addr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf64_Half HDR Elf64_Half.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf64_Section HDR Elf64_Section.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf64_Lword HDR Elf64_Lword.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf64_Off HDR Elf64_Off.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf64_Sword HDR Elf64_Sword.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf64_Sxword HDR Elf64_Sxword.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf64_Word HDR Elf64_Word.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf64_Xword HDR Elf64_Xword.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf64_Relr HDR Elf64_Relr.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(Elf64_auxv_t HDR Elf64_auxv_t.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(
  Elf64_Chdr
  HDR
    Elf64_Chdr.h
  DEPENDS
    .Elf64_Word
    .Elf64_Xword
)
add_header(
  Elf64_Dyn
  HDR
    Elf64_Dyn.h
  DEPENDS
    .Elf64_Addr
    .Elf64_Off
    .Elf64_Sxword
    .Elf64_Xword
)
add_header(
  Elf64_Ehdr
  HDR
    Elf64_Ehdr.h
  DEPENDS
    .Elf64_Addr
    .Elf64_Half
    .Elf64_Off
    .Elf64_Word
)
add_header(Elf64_Nhdr HDR Elf64_Nhdr.h DEPENDS .Elf64_Word)
add_header(Elf32_Move HDR Elf32_Move.h DEPENDS .Elf32_Xword .Elf32_Word .Elf32_Half)
add_header(Elf32_Lib HDR Elf32_Lib.h DEPENDS .Elf32_Word)
add_header(Elf32_Syminfo HDR Elf32_Syminfo.h DEPENDS .Elf32_Half)
add_header(Elf64_Move HDR Elf64_Move.h DEPENDS .Elf64_Xword .Elf64_Half)
add_header(Elf64_Lib HDR Elf64_Lib.h DEPENDS .Elf64_Word)
add_header(Elf64_Syminfo HDR Elf64_Syminfo.h DEPENDS .Elf64_Half)
add_header(
  Elf64_Phdr
  HDR
    Elf64_Phdr.h
  DEPENDS
    .Elf64_Addr
    .Elf64_Off
    .Elf64_Word
    .Elf64_Xword
)
add_header(
  Elf64_Rel
  HDR
    Elf64_Rel.h
  DEPENDS
    .Elf64_Addr
    .Elf64_Xword
)
add_header(
  Elf64_Rela
  HDR
    Elf64_Rela.h
  DEPENDS
    .Elf64_Addr
    .Elf64_Sxword
    .Elf64_Xword
)
add_header(
  Elf64_Shdr
  HDR
    Elf64_Shdr.h
  DEPENDS
    .Elf64_Addr
    .Elf64_Off
    .Elf64_Word
    .Elf64_Xword
)
add_header(
  Elf64_Sym
  HDR
    Elf64_Sym.h
  DEPENDS
    .Elf64_Addr
    .Elf64_Half
    .Elf64_Word
    .Elf64_Xword
)
add_header(
  Elf64_Verdaux
  HDR
    Elf64_Verdaux.h
  DEPENDS
    .Elf64_Word
)
add_header(
  Elf64_Verdef
  HDR
    Elf64_Verdef.h
  DEPENDS
    .Elf64_Half
    .Elf64_Word
)
add_header(
  Elf64_Vernaux
  HDR
    Elf64_Vernaux.h
  DEPENDS
    .Elf64_Half
    .Elf64_Word
)
add_header(
  Elf64_Verneed
  HDR
    Elf64_Verneed.h
  DEPENDS
    .Elf64_Half
    .Elf64_Word
)
add_header(
  Elf64_Versym
  HDR
    Elf64_Versym.h
  DEPENDS
    .Elf64_Half
)

# Arch-specific types
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${LIBC_TARGET_ARCHITECTURE})
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/${LIBC_TARGET_ARCHITECTURE})
endif()

add_type_header(mcontext_t HDR mcontext_t.h)
add_type_header(ucontext_t HDR ucontext_t.h)
add_type_header(struct_user_regs_struct HDR struct_user_regs_struct.h)
add_header(struct_ar_hdr HDR struct_ar_hdr.h)
add_type_header(struct_user_fpregs_struct HDR struct_user_fpregs_struct.h)
add_header(struct_elf_siginfo HDR struct_elf_siginfo.h)
add_header(elf_gregset_t HDR elf_gregset_t.h DEPENDS .struct_user_regs_struct)
add_header(elf_fpregset_t HDR elf_fpregset_t.h DEPENDS .struct_user_fpregs_struct)
add_header(struct_elf_prstatus HDR struct_elf_prstatus.h DEPENDS .elf_gregset_t .pid_t .struct_elf_siginfo .struct_timeval)
add_header(struct_elf_prpsinfo HDR struct_elf_prpsinfo.h DEPENDS .gid_t .pid_t .uid_t)
add_header(prstatus_t HDR prstatus_t.h DEPENDS .struct_elf_prstatus)
add_header(prpsinfo_t HDR prpsinfo_t.h DEPENDS .struct_elf_prpsinfo)
add_header(prgregset_t HDR prgregset_t.h DEPENDS .elf_gregset_t)
add_header(prfpregset_t HDR prfpregset_t.h DEPENDS .elf_fpregset_t)
add_header(psaddr_t HDR psaddr_t.h)
add_header(lwpid_t HDR lwpid_t.h DEPENDS .pid_t)
add_type_header(struct_user HDR struct_user.h)

# UEFI
add_header(EFI_GUID HDR EFI_GUID.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(EFI_CONFIGURATION_TABLE HDR EFI_CONFIGURATION_TABLE.h DEPENDS .EFI_GUID)

add_header(EFI_PHYSICAL_ADDRESS HDR EFI_PHYSICAL_ADDRESS.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(EFI_VIRTUAL_ADDRESS HDR EFI_VIRTUAL_ADDRESS.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)

add_header(EFI_MEMORY_DESCRIPTOR
  HDR
    EFI_MEMORY_DESCRIPTOR.h
  DEPENDS
    libc.include.llvm-libc-macros.stdint_macros
    .EFI_PHYSICAL_ADDRESS
    .EFI_VIRTUAL_ADDRESS
)

add_header(EFI_ALLOCATE_TYPE HDR EFI_ALLOCATE_TYPE.h)
add_header(EFI_EVENT HDR EFI_EVENT.h)
add_header(EFI_INTERFACE_TYPE HDR EFI_INTERFACE_TYPE.h)
add_header(EFI_LOCATE_SEARCH_TYPE HDR EFI_LOCATE_SEARCH_TYPE.h)
add_header(EFI_MEMORY_TYPE HDR EFI_MEMORY_TYPE.h)
add_header(EFI_HANDLE HDR EFI_HANDLE.h)
add_header(EFI_TIME HDR EFI_TIME.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)
add_header(EFI_TIMER_DELAY HDR EFI_TIMER_DELAY.h)
add_header(EFI_TPL HDR EFI_TPL.h DEPENDS .size_t)
add_header(EFI_STATUS HDR EFI_STATUS.h DEPENDS libc.include.llvm-libc-macros.stdint_macros)

add_header(EFI_OPEN_PROTOCOL_INFORMATION_ENTRY
  HDR
    EFI_OPEN_PROTOCOL_INFORMATION_ENTRY.h
  DEPENDS
    libc.include.llvm-libc-macros.stdint_macros
    .EFI_HANDLE
)

add_header(EFI_CAPSULE
  HDR
    EFI_CAPSULE.h
  DEPENDS
    libc.include.llvm-libc-macros.stdint_macros
    .EFI_GUID
)

add_header(EFI_TABLE_HEADER
  HDR
    EFI_TABLE_HEADER.h
  DEPENDS
    libc.include.llvm-libc-macros.stdint_macros
)

add_header(EFI_DEVICE_PATH_PROTOCOL
  HDR
    EFI_DEVICE_PATH_PROTOCOL.h
  DEPENDS
    libc.include.llvm-libc-macros.stdint_macros
)

add_header(EFI_SIMPLE_TEXT_INPUT_PROTOCOL
  HDR
    EFI_SIMPLE_TEXT_INPUT_PROTOCOL.h
  DEPENDS
    libc.include.llvm-libc-macros.EFIAPI_macros
    libc.include.llvm-libc-macros.stdint_macros
    .EFI_EVENT
    .EFI_STATUS
    .char16_t
)

add_header(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL
  HDR
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL.h
  DEPENDS
    libc.include.llvm-libc-macros.EFIAPI_macros
    libc.include.llvm-libc-macros.stdint_macros
    .EFI_STATUS
    .char16_t
    .size_t
)

add_header(EFI_BOOT_SERVICES
  HDR
    EFI_BOOT_SERVICES.h
  DEPENDS
    libc.include.llvm-libc-macros.EFIAPI_macros
    .EFI_ALLOCATE_TYPE
    .EFI_DEVICE_PATH_PROTOCOL
    .EFI_EVENT
    .EFI_INTERFACE_TYPE
    .EFI_LOCATE_SEARCH_TYPE
    .EFI_MEMORY_DESCRIPTOR
    .EFI_MEMORY_TYPE
    .EFI_OPEN_PROTOCOL_INFORMATION_ENTRY
    .EFI_PHYSICAL_ADDRESS
    .EFI_STATUS
    .EFI_TABLE_HEADER
    .EFI_TIMER_DELAY
    .EFI_TPL
    .char16_t
)

add_header(EFI_RUNTIME_SERVICES
  HDR
    EFI_RUNTIME_SERVICES.h
  DEPENDS
    .EFI_CAPSULE
    .EFI_STATUS
    .EFI_TABLE_HEADER
    .EFI_TIME
    .char16_t
)

add_header(EFI_SYSTEM_TABLE
  HDR
    EFI_SYSTEM_TABLE.h
  DEPENDS
    .EFI_BOOT_SERVICES
    .EFI_CONFIGURATION_TABLE
    .EFI_HANDLE
    .EFI_RUNTIME_SERVICES
    .EFI_SIMPLE_TEXT_INPUT_PROTOCOL
    .EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL
    .EFI_STATUS
    .EFI_TABLE_HEADER
    .char16_t
)
add_header(__action_closure_fn_t
  HDR
    __action_closure_fn_t.h
  DEPENDS
    .posix_tnode
    .VISIT
)
add_header(__action_fn_t
  HDR
    __action_fn_t.h
  DEPENDS
    .posix_tnode
    .VISIT
)
add_header(__free_fn_t HDR __free_fn_t.h)
add_header(struct_msqid_ds HDR struct_msqid_ds.h DEPENDS .struct_ipc_perm .time_t .pid_t .size_t)
add_header(struct_msgbuf HDR struct_msgbuf.h)
add_header(struct_shminfo HDR struct_shminfo.h)
add_header(struct_shm_info HDR struct_shm_info.h)
add_header(struct_msginfo HDR struct_msginfo.h)
add_header(struct_signalfd_siginfo HDR struct_signalfd_siginfo.h)
