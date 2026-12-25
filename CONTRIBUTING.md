# Contributing

Changes come as pull requests against `main`. The required checks are
the job "Build" of the Build workflow, which passes only if every job of
that workflow passes, apart from the dependency scan, and the jobs "Build
site" and "Build site (MkDocs)" of the Docs workflow.

**The rules** are those of the template cmake-canonical, each with an ID and
what enforces it: [specification](https://dirkjink.github.io/cmake-canonical/spec/). Cite a rule by its ID (`CODE-9`),
not by a section title. The most important ones on one page:
[CONVENTION.md](CONVENTION.md), which also lists where this project
[deviates](CONVENTION.md#deviations-from-the-template). The rules for the code are in
[code](https://dirkjink.github.io/cmake-canonical/spec/code/) and
[quality](https://dirkjink.github.io/cmake-canonical/spec/quality/).

**The reasons and procedures** are in the template's guide, by task:
[guide](https://dirkjink.github.io/cmake-canonical/guide/). Adding a source file, a directory or a
package: [adding code](https://dirkjink.github.io/cmake-canonical/guide/adding-a-package/).

**Before a pull request**, run at least:

```sh
cmake --workflow --preset ci                      # build and tests, warnings as errors
cmake --preset tidy && cmake --build --preset tidy   # clang-tidy, findings are errors
clang-format --dry-run --Werror $(git ls-files '*.hpp' '*.cpp' '*.cppm' '*.h' '*.c')   # clang-format 19 or newer
codespell
reuse lint                                        # copyright and license of every file
```

The pull request template lists what a reviewer checks. Every new test
carries a rationale block ([TEST-7](https://dirkjink.github.io/cmake-canonical/spec/testing/#test-7)); a
new rule goes into the specification of the template, and a deviation from
one into `CONVENTION.md`.

**License:** by contributing, you agree that your contribution is under the
license of this project ([LICENSE](LICENSE)). You keep your copyright and
may add a line of your own to the header of the files you change; every new
file starts with such a header
([licensing guide](https://dirkjink.github.io/cmake-canonical/guide/licensing/)).

**Security problems** are not reported as issues: [SECURITY.md](SECURITY.md).
