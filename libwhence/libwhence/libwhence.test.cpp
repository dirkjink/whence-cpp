#include <libwhence/libwhence.hpp>

int main() {
  // What is tested: whence::greet() builds the greeting around the name.
  // Success criteria: greet("World") returns exactly "Hello, <World>!";
  //   greet("") returns "Hello, <>!".
  // Why it matters: the greeting is the library's contract; the program and
  //   every other consumer print it unchanged. The API allows an empty
  //   name, which must keep the brackets and add nothing else.
  if (whence::greet("World") != "Hello, <World>!") {
    return 1;
  }
  if (whence::greet("") != "Hello, <>!") {
    return 2;
  }
  return 0;
}
