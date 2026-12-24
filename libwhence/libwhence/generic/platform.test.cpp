#include <libwhence/private/platform.hpp>

int main() {
  // What is tested: the generic implementation of the internal platform layer
  //   reports its own name.
  // Success criteria: whence::details::platform_name() returns "generic".
  // Why it matters: LIBWHENCE_PLATFORM selects one implementation at
  //   configure time; this shows that the selected one was built in.
  return whence::details::platform_name() == "generic" ? 0 : 1;
}
