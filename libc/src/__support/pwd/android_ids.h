//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Android has no /etc/passwd or /etc/group. Its users and groups are a fixed
/// list of system identifiers, ranges whose names are made from the number,
/// and what each partition adds in its own etc/passwd and etc/group. The
/// numbers and the names follow AOSP's android_filesystem_config.h and
/// bionic's grp_pwd.cpp.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_PWD_ANDROID_IDS_H
#define LLVM_LIBC_SRC___SUPPORT_PWD_ANDROID_IDS_H

#include "hdr/stdint_proxy.h"
#include "src/__support/CPP/optional.h"
#include "src/__support/CPP/string_view.h"
#include "src/__support/ctype_utils.h"
#include "src/__support/integer_to_string.h"
#include "src/__support/macros/attributes.h"
#include "src/__support/macros/config.h"
#include <stddef.h>

namespace LIBC_NAMESPACE_DECL {
namespace android {

struct Id {
  const char *name;
  uint32_t id;
};

LIBC_INLINE_VAR constexpr Id SYSTEM_IDS[] = {
    {"root", 0},
    {"daemon", 1},
    {"bin", 2},
    {"sys", 3},
    {"system", 1000},
    {"radio", 1001},
    {"bluetooth", 1002},
    {"graphics", 1003},
    {"input", 1004},
    {"audio", 1005},
    {"camera", 1006},
    {"log", 1007},
    {"compass", 1008},
    {"mount", 1009},
    {"wifi", 1010},
    {"adb", 1011},
    {"install", 1012},
    {"media", 1013},
    {"dhcp", 1014},
    {"sdcard_rw", 1015},
    {"vpn", 1016},
    {"keystore", 1017},
    {"usb", 1018},
    {"drm", 1019},
    {"mdnsr", 1020},
    {"gps", 1021},
    {"media_rw", 1023},
    {"mtp", 1024},
    {"drmrpc", 1026},
    {"nfc", 1027},
    {"sdcard_r", 1028},
    {"clat", 1029},
    {"loop_radio", 1030},
    {"mediadrm", 1031},
    {"package_info", 1032},
    {"sdcard_pics", 1033},
    {"sdcard_av", 1034},
    {"sdcard_all", 1035},
    {"logd", 1036},
    {"shared_relro", 1037},
    {"dbus", 1038},
    {"tlsdate", 1039},
    {"mediaex", 1040},
    {"audioserver", 1041},
    {"metrics_coll", 1042},
    {"metricsd", 1043},
    {"webserv", 1044},
    {"debuggerd", 1045},
    {"mediacodec", 1046},
    {"cameraserver", 1047},
    {"firewall", 1048},
    {"trunks", 1049},
    {"nvram", 1050},
    {"dns", 1051},
    {"dns_tether", 1052},
    {"webview_zygote", 1053},
    {"vehicle_network", 1054},
    {"media_audio", 1055},
    {"media_video", 1056},
    {"media_image", 1057},
    {"tombstoned", 1058},
    {"media_obb", 1059},
    {"ese", 1060},
    {"ota_update", 1061},
    {"automotive_evs", 1062},
    {"lowpan", 1063},
    {"hsm", 1064},
    {"reserved_disk", 1065},
    {"statsd", 1066},
    {"incidentd", 1067},
    {"secure_element", 1068},
    {"lmkd", 1069},
    {"llkd", 1070},
    {"iorapd", 1071},
    {"gpu_service", 1072},
    {"network_stack", 1073},
    {"gsid", 1074},
    {"fsverity_cert", 1075},
    {"credstore", 1076},
    {"external_storage", 1077},
    {"ext_data_rw", 1078},
    {"ext_obb_rw", 1079},
    {"context_hub", 1080},
    {"virtualizationservice", 1081},
    {"artd", 1082},
    {"uwb", 1083},
    {"thread_network", 1084},
    {"diced", 1085},
    {"dmesgd", 1086},
    {"jc_weaver", 1087},
    {"jc_strongbox", 1088},
    {"jc_identitycred", 1089},
    {"sdk_sandbox", 1090},
    {"security_log_writer", 1091},
    {"prng_seeder", 1092},
    {"uprobestats", 1093},
    {"cros_ec", 1094},
    {"mmd", 1095},
    {"update_engine_log", 1096},
    {"ap_firmware", 1097},
    {"pmgd", 1098},
    {"sdv_sd_agent", 1099},
    {"sdv_dt_agent", 1100},
    {"sdv_rpc_agent", 1101},
    {"sdv_init_open_dice", 1102},
    {"aoad", 1103},
    {"shell", 2000},
    {"cache", 2001},
    {"diag", 2002},
    {"net_bt_admin", 3001},
    {"net_bt", 3002},
    {"inet", 3003},
    {"net_raw", 3004},
    {"net_admin", 3005},
    {"net_bw_stats", 3006},
    {"net_bw_acct", 3007},
    {"readproc", 3009},
    {"wakelock", 3010},
    {"uhid", 3011},
    {"readtracefs", 3012},
    {"virtualmachine", 3013},
    {"everybody", 9997},
    {"misc", 9998},
    {"nobody", 9999},
    {"overflowuid", 65534},
};

struct Range {
  uint32_t start;
  uint32_t end;
};

// Identifiers within one Android user. A user's own start at this times the
// user's number.
LIBC_INLINE_VAR constexpr uint32_t USER_OFFSET = 100000;
LIBC_INLINE_VAR constexpr uint32_t OVERFLOW_ID = 65534;
LIBC_INLINE_VAR constexpr Range APP_IDS = {10000, 19999};
LIBC_INLINE_VAR constexpr Range CACHE_GIDS = {20000, 29999};
LIBC_INLINE_VAR constexpr Range EXT_GIDS = {30000, 39999};
LIBC_INLINE_VAR constexpr Range EXT_CACHE_GIDS = {40000, 49999};
LIBC_INLINE_VAR constexpr Range SHARED_GIDS = {50000, 59999};
LIBC_INLINE_VAR constexpr Range ISOLATED_IDS = {90000, 99999};
// Where a partition's own passwd and group files may put identifiers.
LIBC_INLINE_VAR constexpr Range PARTITION_IDS[] = {
    {2900, 2999}, {5000, 5999}, {6000, 7999}};

LIBC_INLINE constexpr bool within(uint32_t id, Range range) {
  return id >= range.start && id <= range.end;
}

LIBC_INLINE bool is_partition_id(uint32_t id) {
  for (const Range &range : PARTITION_IDS)
    if (within(id, range))
      return true;
  return false;
}

// The identifiers an OEM may use without naming them anywhere: oem_<number>.
LIBC_INLINE bool is_oem_id(uint32_t id) {
  return within(id, PARTITION_IDS[0]) || within(id, PARTITION_IDS[1]);
}

LIBC_INLINE const Id *system_id(uint32_t id) {
  for (const Id &entry : SYSTEM_IDS)
    if (entry.id == id)
      return &entry;
  return nullptr;
}

LIBC_INLINE const Id *system_id(cpp::string_view name) {
  for (const Id &entry : SYSTEM_IDS)
    if (name == cpp::string_view(entry.name))
      return &entry;
  return nullptr;
}

// The system identifiers which every Android user has a copy of.
LIBC_INLINE bool shared_with_other_users(uint32_t id) {
  const char *const names[] = {
      "system", "radio",          "log",          "nfc", "bluetooth",
      "shell",  "secure_element", "network_stack"};
  for (const char *name : names) {
    const Id *entry = system_id(cpp::string_view(name));
    if (entry != nullptr && entry->id == id)
      return true;
  }
  return false;
}

// A name made up from an identifier.
class Name {
public:
  LIBC_INLINE void append(cpp::string_view text) {
    for (char c : text)
      if (length_ + 1 < sizeof(text_))
        text_[length_++] = c;
    text_[length_] = '\0';
  }
  LIBC_INLINE void append(uint32_t number) {
    const IntegerToString<uint32_t> digits(number);
    append(digits.view());
  }
  LIBC_INLINE cpp::string_view view() const { return {text_, length_}; }

private:
  char text_[40] = {};
  size_t length_ = 0;
};

// The name of an identifier which is in no list: an app's, an isolated
// process's, an OEM's, or another Android user's copy of a system one. Nothing
// where the number stands for no one.
LIBC_INLINE cpp::optional<Name> made_up_name(uint32_t id, bool group) {
  Name name;
  const uint32_t user = id / USER_OFFSET;
  const uint32_t app = id % USER_OFFSET;
  if (is_oem_id(id)) {
    name.append("oem_");
    name.append(id);
    return name;
  }
  if (id < APP_IDS.start || app == OVERFLOW_ID)
    return cpp::nullopt;

  if (group && within(app, SHARED_GIDS)) {
    // The groups shared between users belong to the first alone.
    if (user != 0)
      return cpp::nullopt;
    name.append("all_a");
    name.append(app - SHARED_GIDS.start);
    return name;
  }
  name.append("u");
  name.append(user);
  name.append("_");
  if (app < APP_IDS.start) {
    const Id *entry = system_id(app);
    if (entry == nullptr || !shared_with_other_users(app))
      return cpp::nullopt;
    name.append(entry->name);
  } else if (within(app, ISOLATED_IDS)) {
    name.append("i");
    name.append(app - ISOLATED_IDS.start);
  } else if (within(app, APP_IDS)) {
    name.append("a");
    name.append(app - APP_IDS.start);
  } else if (group && within(app, CACHE_GIDS)) {
    name.append("a");
    name.append(app - CACHE_GIDS.start);
    name.append("_cache");
  } else if (group && within(app, EXT_GIDS)) {
    name.append("a");
    name.append(app - EXT_GIDS.start);
    name.append("_ext");
  } else if (group && within(app, EXT_CACHE_GIDS)) {
    name.append("a");
    name.append(app - EXT_CACHE_GIDS.start);
    name.append("_ext_cache");
  } else {
    return cpp::nullopt;
  }
  return name;
}

// Takes a number from the front of `text`. Nothing if there is none, or it is
// larger than any identifier's parts can be.
LIBC_INLINE cpp::optional<uint32_t> take_number(cpp::string_view &text) {
  if (text.empty() || !internal::isdigit(text.front()))
    return cpp::nullopt;
  uint64_t value = 0;
  while (!text.empty() && internal::isdigit(text.front())) {
    value = value * 10 + static_cast<uint64_t>(text.front() - '0');
    if (value > UINT32_MAX)
      return cpp::nullopt;
    text.remove_prefix(1);
  }
  return static_cast<uint32_t>(value);
}

// The identifier a made up name stands for: made_up_name backwards. Only the
// name made_up_name would give is taken, so that one identifier has one name.
LIBC_INLINE cpp::optional<uint32_t> made_up_id(cpp::string_view name,
                                               bool group) {
  cpp::string_view rest = name;
  uint32_t id = 0;
  if (rest.starts_with("oem_")) {
    rest.remove_prefix(4);
    auto number = take_number(rest);
    if (!number)
      return cpp::nullopt;
    id = *number;
  } else if (group && rest.starts_with("all_a")) {
    rest.remove_prefix(5);
    auto number = take_number(rest);
    if (!number || *number > SHARED_GIDS.end - SHARED_GIDS.start)
      return cpp::nullopt;
    id = SHARED_GIDS.start + *number;
  } else {
    if (!rest.starts_with("u"))
      return cpp::nullopt;
    rest.remove_prefix(1);
    auto user = take_number(rest);
    if (!user || *user > 1000 || !rest.starts_with("_"))
      return cpp::nullopt;
    rest.remove_prefix(1);
    uint32_t app = 0;
    const Id *entry = system_id(rest);
    if (entry != nullptr) {
      app = entry->id;
      rest = cpp::string_view();
    } else {
      if (!rest.starts_with("a") && !rest.starts_with("i"))
        return cpp::nullopt;
      const bool isolated = rest.front() == 'i';
      rest.remove_prefix(1);
      auto number = take_number(rest);
      if (!number || *number > 9999)
        return cpp::nullopt;
      Range range = isolated ? ISOLATED_IDS : APP_IDS;
      if (group && !isolated) {
        if (rest == "_cache")
          range = CACHE_GIDS;
        else if (rest == "_ext")
          range = EXT_GIDS;
        else if (rest == "_ext_cache")
          range = EXT_CACHE_GIDS;
        if (range.start != APP_IDS.start)
          rest = cpp::string_view();
      }
      app = range.start + *number;
    }
    id = *user * USER_OFFSET + app;
  }
  auto back = made_up_name(id, group);
  if (!rest.empty() || !back || !(back->view() == name))
    return cpp::nullopt;
  return id;
}

// The partitions which may add users and groups, each in <root>/etc/passwd and
// <root>/etc/group, and only under names starting with its own prefix.
struct Partition {
  const char *passwd;
  const char *group;
  const char *prefix;
};

LIBC_INLINE_VAR constexpr Partition PARTITIONS[] = {
    {"/vendor/etc/passwd", "/vendor/etc/group", "vendor_"},
    {"/system/etc/passwd", "/system/etc/group", "system_"},
    {"/system_ext/etc/passwd", "/system_ext/etc/group", "system_ext_"},
    {"/odm/etc/passwd", "/odm/etc/group", "odm_"},
    {"/product/etc/passwd", "/product/etc/group", "product_"},
};

} // namespace android
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_PWD_ANDROID_IDS_H
