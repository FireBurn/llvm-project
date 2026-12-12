//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Definition of macros from syslog.h.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_MACROS_SYSLOG_MACROS_H
#define LLVM_LIBC_MACROS_SYSLOG_MACROS_H

// Where syslogd listens.
#if !defined(__ANDROID__) || defined(LIBC_FULL_BUILD)
#define _PATH_LOG "/dev/log"
#endif

// Options for openlog
#define LOG_PID 0x01
#define LOG_CONS 0x02
#define LOG_ODELAY 0x04
#define LOG_NDELAY 0x08
#define LOG_NOWAIT 0x10
#define LOG_PERROR 0x20

// Facilities for openlog
#define LOG_KERN (0 << 3)
#define LOG_USER (1 << 3)
#define LOG_MAIL (2 << 3)
#define LOG_DAEMON (3 << 3)
#define LOG_AUTH (4 << 3)
#define LOG_SYSLOG (5 << 3)
#define LOG_LPR (6 << 3)
#define LOG_NEWS (7 << 3)
#define LOG_UUCP (8 << 3)
#define LOG_CRON (9 << 3)
#define LOG_AUTHPRIV (10 << 3)
#define LOG_FTP (11 << 3)
#define LOG_LOCAL0 (16 << 3)
#define LOG_LOCAL1 (17 << 3)
#define LOG_LOCAL2 (18 << 3)
#define LOG_LOCAL3 (19 << 3)
#define LOG_LOCAL4 (20 << 3)
#define LOG_LOCAL5 (21 << 3)
#define LOG_LOCAL6 (22 << 3)
#define LOG_LOCAL7 (23 << 3)

// Priorities for syslog
#define LOG_EMERG 0
#define LOG_ALERT 1
#define LOG_CRIT 2
#define LOG_ERR 3
#define LOG_WARNING 4
#define LOG_NOTICE 5
#define LOG_INFO 6
#define LOG_DEBUG 7

// A priority is a facility and a level packed into one int. These take it
// apart and put it back together.
#define LOG_PRIMASK 0x07
#define LOG_PRI(p) ((p) & LOG_PRIMASK)
#define LOG_MAKEPRI(fac, pri) ((fac) | (pri))
#define LOG_FACMASK 0x03f8
#define LOG_FAC(p) (((p) & LOG_FACMASK) >> 3)
#define LOG_NFACILITIES 24

// The mask setlogmask takes: one bit per level.
#define LOG_MASK(pri) (1 << (pri))
#define LOG_UPTO(pri) ((1 << ((pri) + 1)) - 1)

// The names of the priorities and the facilities, as tables a program can
// walk. A program which turns a name from its command line into a number
// asks for them by defining SYSLOG_NAMES before including this, and the
// tables are then defined in whichever of its files did so, which is where
// they have always been. logger and dmesg both want them.
#ifdef SYSLOG_NAMES

// The "no priority" priority, and the facility a periodic mark is logged
// under. Neither is a real one, and neither is accepted by syslog itself.
#define INTERNAL_NOPRI 0x10
#define INTERNAL_MARK LOG_MAKEPRI(LOG_NFACILITIES << 3, 0)

typedef struct _code {
  const char *c_name;
  int c_val;
} CODE;

CODE prioritynames[] = {
    {"alert", LOG_ALERT},     {"crit", LOG_CRIT},
    {"debug", LOG_DEBUG},     {"emerg", LOG_EMERG},
    {"err", LOG_ERR},         {"error", LOG_ERR}, // Deprecated.
    {"info", LOG_INFO},       {"none", INTERNAL_NOPRI},
    {"notice", LOG_NOTICE},   {"panic", LOG_EMERG}, // Deprecated.
    {"warn", LOG_WARNING},                          // Deprecated.
    {"warning", LOG_WARNING}, {NULL, -1}};

CODE facilitynames[] = {
    {"auth", LOG_AUTH},     {"authpriv", LOG_AUTHPRIV}, {"cron", LOG_CRON},
    {"daemon", LOG_DAEMON}, {"ftp", LOG_FTP},           {"kern", LOG_KERN},
    {"lpr", LOG_LPR},       {"mail", LOG_MAIL},         {"mark", INTERNAL_MARK},
    {"news", LOG_NEWS},     {"security", LOG_AUTH}, // Deprecated.
    {"syslog", LOG_SYSLOG}, {"user", LOG_USER},         {"uucp", LOG_UUCP},
    {"local0", LOG_LOCAL0}, {"local1", LOG_LOCAL1},     {"local2", LOG_LOCAL2},
    {"local3", LOG_LOCAL3}, {"local4", LOG_LOCAL4},     {"local5", LOG_LOCAL5},
    {"local6", LOG_LOCAL6}, {"local7", LOG_LOCAL7},     {NULL, -1}};

#endif // SYSLOG_NAMES

#endif // LLVM_LIBC_MACROS_SYSLOG_MACROS_H
