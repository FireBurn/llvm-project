#include "test_binary_properties.h"
#include <signal.h>
#include <string.h>
#include <unistd.h>

// Checks what the attributes the parent set were to do.
static int check_attributes() {
  sigset_t mask;
  if (sigprocmask(SIG_BLOCK, nullptr, &mask) != 0)
    return 10;
  if (sigismember(&mask, SIGUSR1) != 1 || sigismember(&mask, SIGTERM) != 0)
    return 11;
  struct sigaction action;
  if (sigaction(SIGUSR2, nullptr, &action) != 0 || action.sa_handler != SIG_DFL)
    return 12;
  // Ignoring a signal is inherited unless the attributes say otherwise.
  if (sigaction(SIGHUP, nullptr, &action) != 0 || action.sa_handler != SIG_IGN)
    return 13;
  if (getpgid(0) != getpid())
    return 14;
  return 0;
}

int main(int argc, char **argv) {
  if (argc == 2 && strcmp(argv[1], CHECK_ATTRIBUTES) == 0)
    return check_attributes();
  if (argc != 1)
    return 5;
  constexpr size_t bufsize = sizeof(TEXT);
  char buf[bufsize];
  ssize_t readsize = bufsize - 1;
  ssize_t len = read(CHILD_FD, buf, readsize);
  if (len != readsize) {
    return 1;
  }
  buf[readsize] = '\0'; // Null terminator
  if (close(CHILD_FD) != 0)
    return 2;
  if (strcmp(buf, TEXT) != 0)
    return 3;
  return 0;
}
