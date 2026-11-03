//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Unittests for the hosts database
///
//===----------------------------------------------------------------------===//

#include "hdr/errno_macros.h"
#include "hdr/fcntl_macros.h"
#include "hdr/netdb_macros.h"
#include "hdr/sys_socket_macros.h"
#include "hdr/sys_stat_macros.h"
#include "hdr/types/ssize_t.h"
#include "hdr/types/struct_hostent.h"
#include "src/__support/CPP/string_view.h"
#include "src/fcntl/open.h"
#include "src/netdb/endhostent.h"
#include "src/netdb/gethostbyname.h"
#include "src/netdb/gethostbyname_r.h"
#include "src/netdb/gethostent.h"
#include "src/netdb/gethostent_r.h"
#include "src/netdb/resolv/hosts.h"
#include "src/netdb/sethostent.h"
#include "src/stdio/remove.h"
#include "src/unistd/close.h"
#include "src/unistd/write.h"
#include "test/UnitTest/ErrnoCheckingTest.h"
#include "test/UnitTest/Test.h"

using string_view = LIBC_NAMESPACE::cpp::string_view;

static constexpr string_view CONTENTS = "# A comment, then a blank line.\n"
                                        "\n"
                                        "192.0.2.7 first one uno # rest\n"
                                        "2001:db8::1 six\n"
                                        "::1 loop\n"
                                        "::ffff:192.0.2.9 mapped\n"
                                        "192.0.2.10\n"
                                        "nonsense name\n";

class LlvmLibcGetHostEntTest
    : public LIBC_NAMESPACE::testing::ErrnoCheckingTest {
  LIBC_NAMESPACE::CString path = libc_make_test_file_path("gethostent.test");

public:
  void SetUp() override {
    ErrnoCheckingTest::SetUp();
    int fd = LIBC_NAMESPACE::open(path, O_WRONLY | O_CREAT | O_TRUNC, S_IRWXU);
    ASSERT_GE(fd, 0);
    ASSERT_EQ(LIBC_NAMESPACE::write(fd, CONTENTS.data(), CONTENTS.size()),
              static_cast<ssize_t>(CONTENTS.size()));
    ASSERT_EQ(LIBC_NAMESPACE::close(fd), 0);
    LIBC_NAMESPACE::resolv::TESTONLY_set_hosts_path(path);
  }

  void TearDown() override {
    LIBC_NAMESPACE::endhostent();
    LIBC_NAMESPACE::resolv::TESTONLY_set_hosts_path(nullptr);
    LIBC_NAMESPACE::remove(path);
    ErrnoCheckingTest::TearDown();
  }

  static bool is_entry(const struct hostent *entry, const char *name,
                       unsigned char first, unsigned char last) {
    return entry != nullptr && string_view(entry->h_name) == name &&
           entry->h_addrtype == AF_INET && entry->h_length == 4 &&
           static_cast<unsigned char>(entry->h_addr_list[0][0]) == first &&
           static_cast<unsigned char>(entry->h_addr_list[0][3]) == last &&
           entry->h_addr_list[1] == nullptr;
  }
};

TEST_F(LlvmLibcGetHostEntTest, ReadsEachIpv4Entry) {
  LIBC_NAMESPACE::sethostent(0);
  struct hostent *entry = LIBC_NAMESPACE::gethostent();
  ASSERT_TRUE(is_entry(entry, "first", 192, 7));
  EXPECT_STREQ(entry->h_aliases[0], "one");
  EXPECT_STREQ(entry->h_aliases[1], "uno");
  EXPECT_TRUE(entry->h_aliases[2] == nullptr);

  // The interface cannot return an IPv6 address, but the loopback one and one
  // that stands for an IPv4 address have an equivalent.
  EXPECT_TRUE(is_entry(LIBC_NAMESPACE::gethostent(), "loop", 127, 1));
  EXPECT_TRUE(is_entry(LIBC_NAMESPACE::gethostent(), "mapped", 192, 9));
  EXPECT_TRUE(LIBC_NAMESPACE::gethostent() == nullptr);
}

TEST_F(LlvmLibcGetHostEntTest, TheEndStaysReachedUntilAskedToStartAgain) {
  LIBC_NAMESPACE::sethostent(1);
  EXPECT_TRUE(is_entry(LIBC_NAMESPACE::gethostent(), "first", 192, 7));
  EXPECT_TRUE(is_entry(LIBC_NAMESPACE::gethostent(), "loop", 127, 1));
  EXPECT_TRUE(is_entry(LIBC_NAMESPACE::gethostent(), "mapped", 192, 9));
  EXPECT_TRUE(LIBC_NAMESPACE::gethostent() == nullptr);
  EXPECT_TRUE(LIBC_NAMESPACE::gethostent() == nullptr);

  LIBC_NAMESPACE::sethostent(0);
  EXPECT_TRUE(is_entry(LIBC_NAMESPACE::gethostent(), "first", 192, 7));
}

TEST_F(LlvmLibcGetHostEntTest, EndingWithoutStartingIsHarmless) {
  LIBC_NAMESPACE::endhostent();
  LIBC_NAMESPACE::endhostent();
}

TEST_F(LlvmLibcGetHostEntTest, AnEntryThatDoesNotFitIsReadAgain) {
  LIBC_NAMESPACE::sethostent(0);
  struct hostent host;
  struct hostent *result = &host;
  char small[4];
  char large[1024];
  int error = 0;
  EXPECT_EQ(LIBC_NAMESPACE::gethostent_r(&host, small, sizeof(small), &result,
                                         &error),
            ERANGE);
  EXPECT_TRUE(result == nullptr);
  EXPECT_EQ(error, NETDB_INTERNAL);
  EXPECT_EQ(LIBC_NAMESPACE::gethostent_r(&host, large, sizeof(large), &result,
                                         &error),
            0);
  EXPECT_TRUE(is_entry(result, "first", 192, 7));
  EXPECT_EQ(error, 0);

  // Starting again forgets it.
  EXPECT_EQ(LIBC_NAMESPACE::gethostent_r(&host, small, sizeof(small), &result,
                                         &error),
            ERANGE);
  LIBC_NAMESPACE::sethostent(0);
  EXPECT_TRUE(is_entry(LIBC_NAMESPACE::gethostent(), "first", 192, 7));
}

TEST_F(LlvmLibcGetHostEntTest, ReentrantLookupsLeaveTheOtherAnswerAlone) {
  struct hostent *kept = LIBC_NAMESPACE::gethostbyname("192.0.2.1");
  ASSERT_TRUE(is_entry(kept, "192.0.2.1", 192, 1));
  struct hostent host;
  struct hostent *result = nullptr;
  char buffer[1024];
  int error = 0;
  ASSERT_EQ(LIBC_NAMESPACE::gethostbyname_r("192.0.2.2", &host, buffer,
                                            sizeof(buffer), &result, &error),
            0);
  EXPECT_TRUE(is_entry(result, "192.0.2.2", 192, 2));
  EXPECT_TRUE(is_entry(kept, "192.0.2.1", 192, 1));

  // Not finding a host is not an error of the function.
  EXPECT_EQ(LIBC_NAMESPACE::gethostbyname_r(nullptr, &host, buffer,
                                            sizeof(buffer), &result, &error),
            0);
  EXPECT_TRUE(result == nullptr);
  EXPECT_EQ(error, HOST_NOT_FOUND);
}
