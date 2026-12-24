#include <whence/utility.hpp>

#include <libwhence/libwhence.hpp>

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <span>

// The exit code tells the caller whether the output is complete: an
// exception or an output that cannot be written (a full disk, a closed
// pipe) ends with EXIT_FAILURE and a message on stderr, never with 0.
int main(int argc, char** argv) {
  try {
    const std::span<char* const> args(argv, static_cast<std::size_t>(argc));
    std::cout << whence::greet(whence_app::pick_name(args)) << '\n'
              << std::flush;
  } catch (const std::exception& error) {
    std::cerr << "whence: " << error.what() << '\n';
    return EXIT_FAILURE;
  }
  if (!std::cout) {
    std::cerr << "whence: cannot write the output\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
