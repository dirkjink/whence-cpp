// SPDX-FileCopyrightText: 2026 dirkjink
//
// SPDX-License-Identifier: MIT

#include <libwhence/private/sha256.hpp>

#include <string>

int main() {
  // What is tested: whence::details::sha256() against published digests, for
  //   inputs on both sides of the padding's block boundary.
  // Success criteria: the digests of "", "abc", the 56-byte message and one
  //   million "a" are those of the FIPS 180-4 examples; 55 and 64 bytes,
  //   where the padding just fits or needs a block of its own, give the
  //   digests that sha256sum prints.
  // Why it matters: patches are identified and the fingerprint is built by
  //   this function; a wrong digest would reject every correct patch.
  using whence::details::sha256;
  if (sha256("") !=
      "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") {
    return 1;
  }
  if (sha256("abc") !=
      "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") {
    return 2;
  }
  if (sha256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") !=
      "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1") {
    return 3;
  }
  if (sha256(std::string(1'000'000, 'a')) !=
      "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0") {
    return 4;
  }
  if (sha256(std::string(55, 'a')) !=
      "9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318") {
    return 5;
  }
  if (sha256(std::string(64, 'a')) !=
      "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb") {
    return 6;
  }
  return 0;
}
